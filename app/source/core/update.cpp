#include "update.hpp"

#include <algorithm>
#include <cstdio>
#include <vector>

#include "files.hpp"
#include "ini.hpp"
#include "json.hpp"
#include "paths.hpp"
#include "sha256.hpp"
#include "zip.hpp"

namespace update {

namespace {

constexpr const char *UrlPrefix = "https://github.com/anto-scar/MissionControl-USB/releases/download/";
const std::string Staging = std::string(paths::Update) + "/new";
const std::string Previous = std::string(paths::Update) + "/previous";
const std::string Journal = std::string(paths::Update) + "/journal.txt";

bool StartsWith(const std::string &text, const std::string &prefix) { return text.compare(0, prefix.size(), prefix) == 0; }
bool EndsWith(const std::string &text, const std::string &suffix) {
    return text.size() >= suffix.size() && text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

// A package can only touch the files this project owns
bool IsAllowed(const std::string &name) {
    static constexpr const char *Prefixes[] = {
        "atmosphere/contents/010000000000bd00/", "atmosphere/contents/690000000000000D/",
        "atmosphere/exefs_patches/bluetooth_patches/", "atmosphere/exefs_patches/btm_patches/", "atmosphere/exefs_patches/hid_patches/",
        "config/MissionControl/", "config/sys-con/", "switch/controller-manager.nro", "switch/.overlays/controller-manager.ovl"};
    if (name.find("..") != std::string::npos || name.find('\\') != std::string::npos || name.find(':') != std::string::npos)
        return false;
    return std::any_of(std::begin(Prefixes), std::end(Prefixes), [&](const char *prefix) { return StartsWith(name, prefix); });
}

// The user's own settings and choices win over the ones in the package
bool KeepExisting(const std::string &path) {
    if (EndsWith(path, "/flags/boot2.flag"))
        return files::Exists(files::Parent(files::Parent(path)) + "/exefs.nsp");
    return (path == paths::UsbConfig || path == paths::BluetoothConfig) && files::Exists(path);
}

struct Change {
    std::string path;
    bool replaces; // An older file was there
};

bool Undo(const std::vector<Change> &changes) {
    bool ok = true;
    for (auto change = changes.rbegin(); change != changes.rend(); ++change) {
        const std::string saved = Previous + change->path;
        if (change->replaces) {
            if (!files::Exists(saved))
                continue; // It had not been moved yet
            files::Remove(change->path);
            ok = files::Rename(saved, change->path) && ok;
        } else if (!files::Exists(Staging + change->path)) {
            files::Remove(change->path);
        }
    }
    return ok;
}

} // namespace

std::string PackagePath() { return std::string(paths::Update) + "/package.zip"; }

Error ParseRelease(const std::string &text, Release *out) {
    Json json;
    if (!Json::Parse(text, &json) || json["tag_name"].String().empty())
        return Error::BadReply;
    out->tag = json["tag_name"].String();
    out->notes = json["body"].String();
    for (const Json &asset : json["assets"].Items()) {
        const std::string &name = asset["name"].String();
        const std::string &url = asset["browser_download_url"].String();
        const std::string &digest = asset["digest"].String();
        if (!StartsWith(name, "MissionControl-USB-") || !EndsWith(name, ".zip") || !StartsWith(url, UrlPrefix) || !StartsWith(digest, "sha256:"))
            continue;
        out->url = url;
        out->sha256 = Lower(digest.substr(7));
        out->size = static_cast<uint64_t>(asset["size"].Number());
        return Error::None;
    }
    return Error::NoPackage;
}

Error Verify(const Release &release) {
    FILE *file = fopen(files::Real(PackagePath()).c_str(), "rb");
    if (!file)
        return Error::SdCard;
    Sha256 hash;
    std::vector<uint8_t> buffer(64 * 1024);
    size_t count;
    while ((count = fread(buffer.data(), 1, buffer.size(), file)) > 0)
        hash.Update(buffer.data(), count);
    const bool readable = !ferror(file);
    fclose(file);
    if (!readable)
        return Error::SdCard;
    return hash.HexDigest() == release.sha256 ? Error::None : Error::BadChecksum;
}

Error Install(const std::function<void(int, int)> &progress) {
    if (!files::RemoveTree(Staging) || !files::RemoveTree(Previous))
        return Error::SdCard;

    std::vector<std::string> targets;
    {
        ZipReader zip;
        if (!zip.Open(PackagePath()))
            return Error::BadPackage;
        const int total = static_cast<int>(zip.Entries().size());
        int done = 0;
        for (const ZipReader::Entry &entry : zip.Entries()) {
            progress(done++, total);
            if (entry.IsDirectory())
                continue;
            if (!IsAllowed(entry.name)) {
                files::RemoveTree(Staging);
                return Error::BadPackage;
            }
            if (!zip.Extract(entry, Staging + "/" + entry.name)) {
                files::RemoveTree(Staging);
                return Error::BadPackage;
            }
            targets.push_back("/" + entry.name);
        }
        progress(total, total);
    }
    // Both modules and the app must be there: anything else is not one of our packages
    for (const std::string &needed : {std::string(paths::BluetoothModule) + "/exefs.nsp", std::string(paths::UsbModule) + "/exefs.nsp",
                                      std::string("/switch/controller-manager.nro")}) {
        if (std::find(targets.begin(), targets.end(), needed) == targets.end()) {
            files::RemoveTree(Staging);
            return Error::BadPackage;
        }
    }

    std::vector<Change> changes;
    std::string journal;
    for (const std::string &path : targets) {
        if (KeepExisting(path))
            continue;
        const bool replaces = files::Exists(path);
        changes.push_back({path, replaces});
        journal += std::string(replaces ? "R " : "N ") + path + "\n";
        if (!files::MakeDirectories(files::Parent(path)) || !files::MakeDirectories(files::Parent(Previous + path)))
            return Error::SdCard;
    }
    if (!files::Write(Journal, journal))
        return Error::SdCard;

    // From here on only renames, which are quick
    for (const Change &change : changes) {
        const bool moved = !change.replaces || files::Rename(change.path, Previous + change.path);
        if (!moved || !files::Rename(Staging + change.path, change.path)) {
            if (Undo(changes))
                files::Remove(Journal);
            return Error::SdCard;
        }
    }
    files::Remove(Journal);
    files::Remove(PackagePath());
    files::RemoveTree(Staging);
    files::RemoveTree(Previous);
    return Error::None;
}

bool RecoverInterrupted() {
    std::string journal;
    if (!files::Read(Journal, &journal))
        return false;
    std::vector<Change> changes;
    for (const std::string &line : SplitLines(journal))
        if (line.size() > 2)
            changes.push_back({line.substr(2), line[0] == 'R'});
    if (!Undo(changes))
        return true;
    files::Remove(Journal);
    files::RemoveTree(Staging);
    files::RemoveTree(Previous);
    return true;
}

} // namespace update
