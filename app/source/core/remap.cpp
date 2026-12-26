#include "remap.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

#include "files.hpp"
#include "paths.hpp"

namespace remap {

namespace {

bool IsPadId(const std::string &text) {
    if (text.size() != 9 || text[4] != '-')
        return false;
    for (size_t i = 0; i < text.size(); i++)
        if (i != 4 && !std::isxdigit(static_cast<unsigned char>(text[i])))
            return false;
    return true;
}

std::string OriginalPath(const std::string &id) { return std::string(paths::Remaps) + "/" + id + ".ini"; }

const char *VendorName(const std::string &id) {
    static constexpr std::pair<const char *, const char *> Vendors[] = {
        {"044f", "Thrustmaster"}, {"045e", "Microsoft"}, {"046d", "Logitech"}, {"054c", "Sony"}, {"057e", "Nintendo"},
        {"0738", "Mad Catz"}, {"0e6f", "PDP"}, {"0f0d", "Hori"}, {"10f5", "Turtle Beach"}, {"1532", "Razer"},
        {"20d6", "PowerA"}, {"24c6", "PowerA"}, {"28de", "Valve"}, {"2dc8", "8BitDo"}, {"3537", "GameSir"}};
    for (const auto &[vendor, name] : Vendors)
        if (id.compare(0, 4, vendor) == 0)
            return name;
    return "";
}

std::string PadName(const Ini &config, const std::string &id) {
    const std::string comment = config.SectionComment(id);
    if (!comment.empty() && comment.rfind("Automatically added", 0) != 0)
        return comment;
    const std::string vendor = VendorName(id);
    const std::string profile = config.Get(id, "profile", "");
    if (vendor.empty())
        return profile;
    return profile.empty() ? vendor : vendor + " (" + profile + ")";
}

std::vector<std::string> PadsInLog(const std::string &log) {
    std::vector<std::string> ids;
    for (size_t at = log.rfind('['); at != std::string::npos; at = at == 0 ? std::string::npos : log.rfind('[', at - 1)) {
        if (at + 10 >= log.size() || log[at + 10] != ']')
            continue;
        const std::string id = Lower(log.substr(at + 1, 9));
        if (IsPadId(id) && std::find(ids.begin(), ids.end(), id) == ids.end())
            ids.push_back(id);
    }
    return ids;
}

// sys-con ignores the pad's own section when it contradicts the USB interface, and says so in the log:
// "[045e-028e] is configured as 'xbox360' but its USB interface is 'xboxone' - using the latter"
std::string ForcedProfile(const std::string &id, const std::string &log) {
    const std::string start = "[" + id + "] is configured as '";
    const size_t line = log.rfind(start);
    if (line == std::string::npos)
        return "";
    const std::string text = log.substr(line, log.find('\n', line) - line);
    const std::string before = "its USB interface is '";
    const size_t begin = text.find(before);
    if (begin == std::string::npos)
        return "";
    const size_t end = text.find('\'', begin + before.size());
    return end == std::string::npos ? "" : text.substr(begin + before.size(), end - begin - before.size());
}

// "0" and an empty value both mean that no button is bound
std::string Normalize(const std::string &binding) { return binding == "0" ? "" : binding; }

std::array<std::string, Count> Bindings(const Ini &config, const std::string &id, const std::string &forcedProfile) {
    std::array<std::string, Count> bindings;
    const std::string profile = forcedProfile.empty() ? config.Get(id, "profile", "") : forcedProfile;
    for (int i = 0; i < Count; i++) {
        const std::string key = Functions[i].key;
        std::string value = config.Get("default", key, "");
        if (!profile.empty())
            value = config.Get(profile, key, value);
        if (forcedProfile.empty())
            value = config.Get(id, key, value);
        bindings[i] = Normalize(value);
    }
    return bindings;
}

} // namespace

std::vector<Pad> ListPads(const Ini &config, const std::string &log) {
    std::vector<Pad> pads;
    const std::vector<std::string> remapped = files::List(paths::Remaps);
    const auto add = [&](const std::string &id, bool seen) {
        if (std::none_of(pads.begin(), pads.end(), [&](const Pad &pad) { return pad.id == id; }))
            pads.push_back({id, PadName(config, id), seen, std::find(remapped.begin(), remapped.end(), id + ".ini") != remapped.end()});
    };
    for (const std::string &id : PadsInLog(log))
        if (config.HasSection(id))
            add(id, true);
    for (const std::string &section : config.Sections())
        if (IsPadId(section))
            add(section, false);
    std::stable_partition(pads.begin(), pads.end(), [](const Pad &pad) { return pad.seen || pad.remapped; });
    return pads;
}

int Mapping::FunctionOf(int button) const {
    if (!HasButton(button))
        return None;
    if (current[button] == original[button])
        return button;
    for (int i = 0; i < Count; i++)
        if (current[i] == original[button] && current[i] != original[i])
            return i;
    return None;
}

void Mapping::Assign(int button, int function) {
    const int previous = FunctionOf(button);
    if (previous == function || !HasButton(button))
        return;
    if (previous == None)
        current[function] = original[button];
    else
        std::swap(current[previous], current[function]);
}

Mapping Load(const Ini &config, const std::string &id, const std::string &log) {
    Mapping mapping;
    std::string saved;
    if (files::Read(OriginalPath(id), &saved)) {
        // Already remapped here: the pad's section holds the result, the saved copy holds the original
        mapping.current = Bindings(config, id, "");
        Ini before = config;
        before.SetSectionBody(id, saved);
        mapping.original = Bindings(before, id, ForcedProfile(id, log));
    } else {
        mapping.original = mapping.current = Bindings(config, id, ForcedProfile(id, log));
    }
    return mapping;
}

bool Save(const std::string &id, const Mapping &mapping, const std::string &log) {
    if (!mapping.IsChanged())
        return Reset(id);

    Ini config;
    if (!config.Load(paths::UsbConfig))
        return false;
    if (!files::Exists(OriginalPath(id))) {
        if (!files::MakeDirectories(paths::Remaps) || !files::Write(OriginalPath(id), config.SectionBody(id)))
            return false;
    }
    const std::string forced = ForcedProfile(id, log);
    if (!forced.empty()) {
        config.Set(id, "driver", forced);
        config.Set(id, "profile", forced);
    }
    for (int i = 0; i < Count; i++)
        config.Set(id, Functions[i].key, mapping.current[i]);
    return config.Save(paths::UsbConfig);
}

bool Reset(const std::string &id) {
    std::string saved;
    if (!files::Read(OriginalPath(id), &saved))
        return !files::Exists(OriginalPath(id));
    Ini config;
    if (!config.Load(paths::UsbConfig))
        return false;
    config.SetSectionBody(id, saved);
    return config.Save(paths::UsbConfig) && files::Remove(OriginalPath(id));
}

} // namespace remap
