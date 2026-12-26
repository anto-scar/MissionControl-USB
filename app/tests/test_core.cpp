// Tests of everything that does not need a screen. Usage: test_core <empty folder> <sys-con config.ini> <release zip> [GitHub reply about that zip]
#include <zlib.h>
#include <cstdio>
#include <cstring>

#include "../source/core/backup.hpp"
#include "../source/core/files.hpp"
#include "../source/core/ini.hpp"
#include "../source/core/json.hpp"
#include "../source/core/modules.hpp"
#include "../source/core/remap.hpp"
#include "../source/core/report.hpp"
#include "../source/core/sha256.hpp"
#include "../source/core/update.hpp"
#include "../source/core/zip.hpp"
#include "platform_host.hpp"

static int g_checks = 0, g_failures = 0;
#define CHECK(condition) \
    do { \
        g_checks++; \
        if (!(condition)) { \
            g_failures++; \
            printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        } \
    } while (0)

static std::string ReadOutside(const char *path) {
    files::SetRoot("");
    std::string text;
    files::Read(path, &text);
    return text;
}

static std::string Sha(const std::string &data) {
    Sha256 hash;
    hash.Update(data.data(), data.size());
    return hash.HexDigest();
}

// Builds a stored-only zip, to test packages that must be refused
static std::string MakeZip(const std::vector<std::pair<std::string, std::string>> &entries, bool badCrc = false) {
    std::string body, directory;
    const auto put = [](std::string *out, uint32_t value, int bytes) {
        for (int i = 0; i < bytes; i++)
            *out += static_cast<char>(value >> (8 * i));
    };
    for (const auto &[name, data] : entries) {
        const uint32_t crc = crc32(0, reinterpret_cast<const Bytef *>(data.data()), data.size()) ^ (badCrc ? 1 : 0), offset = body.size();
        std::string common;
        put(&common, 20, 2); put(&common, 0, 2); put(&common, 0, 2); put(&common, 0, 4); put(&common, crc, 4);
        put(&common, data.size(), 4); put(&common, data.size(), 4); put(&common, name.size(), 2); put(&common, 0, 2);
        put(&body, 0x04034b50, 4);
        body += common + name + data;
        put(&directory, 0x02014b50, 4); put(&directory, 20, 2);
        directory += common;
        put(&directory, 0, 2); put(&directory, 0, 2); put(&directory, 0, 2); put(&directory, 0, 4); put(&directory, offset, 4);
        directory += name;
    }
    std::string end;
    put(&end, 0x06054b50, 4); put(&end, 0, 4); put(&end, entries.size(), 2); put(&end, entries.size(), 2);
    put(&end, directory.size(), 4); put(&end, body.size(), 4); put(&end, 0, 2);
    return body + directory + end;
}

static void TestIni() {
    Ini ini;
    ini.Parse("; top\n[General]\n;enable_rumble=true\nEnable_Rumble = false ; note\r\n\n[misc]\ncolor = #112233\n");
    CHECK(ini.Get("general", "enable_rumble", "?") == "false");
    CHECK(ini.Get("MISC", "color", "?") == "#112233");
    CHECK(!ini.Get("misc", "enable_rumble"));
    ini.Set("general", "enable_motion", "false");
    ini.Set("misc", "COLOR", "x");
    ini.Set("new", "key", "");
    CHECK(ini.Get("new", "key", "?").empty());
    CHECK(ini.Text().find("; top") == 0 && ini.Text().find(";enable_rumble=true") != std::string::npos);
    CHECK(ini.Get("misc", "color", "") == "x" && ini.Get("general", "enable_motion", "") == "false");
    ini.SetSectionBody("misc", "a=1\nb=2\n");
    CHECK(ini.SectionBody("misc") == "a=1\nb=2\n" && ini.Get("new", "key"));
}

static void TestVersionShaJson() {
    CHECK(Version::Parse("v2.0.0") > Version::Parse("1.9.12") && Version::Parse("v2.1") == (Version{2, 1, 0}));
    CHECK(Version::Parse("garbage") == Version{});
    CHECK(Sha("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(Sha("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(Sha(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    Json json;
    CHECK(Json::Parse(R"({"a":[1,{"b":"x\n\u00e8\ud83d\ude00"}],"t":true,"f":false,"n":null})", &json));
    CHECK(json["a"].Items()[1]["b"].String() == "x\n\xC3\xA8\xF0\x9F\x98\x80" && json["t"].Bool() && !json["f"].Bool());
    CHECK(json["missing"]["deeper"].String().empty());
    CHECK(!Json::Parse("{\"a\":", &json) && !Json::Parse("{} x", &json) && !Json::Parse(std::string(100, '['), &json));
}

static void TestRemap(const std::string &factory) {
    files::MakeDirectories("/config/sys-con");
    const std::string added = "\n[0e6f-9999] ; Automatically added on 2026-12-25 10:00:00 UTC\nprofile=xboxone\n";
    CHECK(files::Write(paths::UsbConfig, factory + added));
    const std::string log = "|I| [057e-2009] plugged !\n|I| [0e6f-9999] plugged !\n|W| [zzzz-0000] no\n";
    Ini config;
    CHECK(config.Load(paths::UsbConfig));
    auto pads = remap::ListPads(config, log);
    CHECK(pads.size() > 20 && pads[0].id == "0e6f-9999" && pads[0].seen && pads[0].name == "PDP (xboxone)");

    remap::Mapping mapping = remap::Load(config, "0e6f-9999", log);
    CHECK(mapping.original[0] == "2" && mapping.original[1] == "1" && mapping.original[6] == "Rx" && mapping.original[12] == "32");
    mapping.Assign(0, 1); // A does B, so B does A
    CHECK(mapping.FunctionOf(0) == 1 && mapping.FunctionOf(1) == 0);
    mapping.Assign(1, 6); // B does ZL, so ZL does A
    CHECK(mapping.FunctionOf(0) == 1 && mapping.FunctionOf(1) == 6 && mapping.FunctionOf(6) == 0);
    CHECK(remap::Save("0e6f-9999", mapping, log));
    config.Load(paths::UsbConfig);
    CHECK(config.Get("0e6f-9999", "b", "") == "2" && config.Get("0e6f-9999", "zl", "") == "1" && config.Get("0e6f-9999", "a", "") == "Rx");
    const remap::Mapping again = remap::Load(config, "0e6f-9999", log);
    CHECK(again.original == mapping.original && again.current == mapping.current && again.FunctionOf(6) == 0);
    CHECK(remap::ListPads(config, "")[0].remapped);

    CHECK(remap::Reset("0e6f-9999"));
    std::string text;
    files::Read(paths::UsbConfig, &text);
    CHECK(text == Ini([&] { Ini i; i.Parse(factory + added); return i; }()).Text());

    // Undoing every change by hand is the same as resetting
    remap::Mapping back = again;
    back.current = back.original;
    CHECK(remap::Save("0e6f-9999", again, log) && remap::Save("0e6f-9999", back, log) && files::List(paths::Remaps).empty());

    // Pad whose section contradicts its USB interface: sys-con would ignore the section without the right profile
    const std::string forcedLog = "|W| [0e6f-9999] is configured as 'xbox360' but its USB interface is 'xboxone' - using the latter\n";
    SetIni(paths::UsbConfig, "0e6f-9999", "profile", "xbox360");
    config.Load(paths::UsbConfig);
    remap::Mapping forced = remap::Load(config, "0e6f-9999", forcedLog);
    CHECK(forced.original[4] == "8"); // L of the xboxone profile, not 5 as in xbox360
    forced.Assign(4, 5);
    CHECK(remap::Save("0e6f-9999", forced, forcedLog));
    CHECK(GetIni(paths::UsbConfig, "0e6f-9999", "driver", "") == "xboxone" && GetIni(paths::UsbConfig, "0e6f-9999", "r", "") == "8");
    config.Load(paths::UsbConfig);
    CHECK(remap::Load(config, "0e6f-9999", forcedLog).current == forced.current);
}

static void TestBackup() {
    files::Write(paths::Settings, "[general]\nlanguage=it\n");
    std::string before, after;
    files::Read(paths::UsbConfig, &before);
    CHECK(backup::Create("2026-12-26 10.00.00") && backup::Create("2026-12-26 11.00.00"));
    CHECK(remap::Reset("0e6f-9999"));
    files::Write(paths::UsbConfig, "broken");
    CHECK(backup::List().size() == 2 && backup::List()[0] == "2026-12-26 11.00.00");
    CHECK(backup::Restore("2026-12-26 11.00.00"));
    files::Read(paths::UsbConfig, &after);
    CHECK(before == after && files::List(paths::Remaps).size() == 1);
    CHECK(backup::Delete("2026-12-26 10.00.00") && backup::List().size() == 1);
    CHECK(!backup::Restore("missing") && !backup::Delete(""));
}

static void TestReport() {
    files::MakeDirectories("/config/MissionControl");
    files::Write(paths::BluetoothConfig, "[bluetooth]\nhost_address=04:20:69:04:20:69\n[general]\nenable_rumble=false\n");
    files::Write(paths::BluetoothLog, std::string(300 * 1024, 'x') + "\nlast line\n");
    std::string path, text;
    CHECK(report::Export(&path) && files::Read(path, &text));
    CHECK(text.find("04:20") == std::string::npos && text.find("host_address=(hidden)") != std::string::npos);
    CHECK(text.find("enable_rumble=false") != std::string::npos && text.find("last line") != std::string::npos && text.size() < 300 * 1024);
    CHECK(text.find("Firmware: 23.6.0") != std::string::npos);
}

static std::string ReleaseJson(const std::string &zip, const std::string &url) {
    return R"({"tag_name":"v9.0.0","body":"notes","assets":[{"name":"notes.txt"},{"name":"MissionControl-USB-v9.0.0.zip","size":)" + std::to_string(zip.size()) +
           R"(,"digest":"sha256:)" + Sha(zip) + R"(","browser_download_url":")" + url + "\"}]}";
}

static void TestUpdate(const std::string &package) {
    const std::string url = "https://github.com/anto-scar/MissionControl-USB/releases/download/v9.0.0/MissionControl-USB-v9.0.0.zip";
    const auto quiet = [](int, int) {};
    update::Release release;
    CHECK(update::ParseRelease(ReleaseJson(package, url), &release) == update::Error::None && release.tag == "v9.0.0" && release.size == package.size());
    CHECK(update::ParseRelease(ReleaseJson(package, "https://example.com/a.zip"), &release) == update::Error::NoPackage);
    CHECK(update::ParseRelease("<html>", &release) == update::Error::BadReply);
    update::ParseRelease(ReleaseJson(package, url), &release);

    const std::string module = std::string(paths::UsbModule) + "/exefs.nsp", flag = std::string(paths::UsbModule) + "/flags/boot2.flag";
    std::string settings, text;
    files::Read(paths::UsbConfig, &settings);
    files::MakeDirectories(files::Parent(module));
    files::Write(module, "old module");
    files::MakeDirectories("/switch");
    files::Write("/switch/controller-manager.nro", "old app");
    files::MakeDirectories(paths::Update);

    files::Write(update::PackagePath(), package + "x");
    CHECK(update::Verify(release) == update::Error::BadChecksum);
    files::Write(update::PackagePath(), package);
    CHECK(update::Verify(release) == update::Error::None);

    // Refused packages must not change anything
    const std::pair<std::string, std::string> needed[] = {{"atmosphere/contents/010000000000bd00/exefs.nsp", "a"},
                                                          {"atmosphere/contents/690000000000000D/exefs.nsp", "b"}, {"switch/controller-manager.nro", "c"}};
    const std::string bad[] = {package.substr(0, package.size() / 2), "not a zip", MakeZip({needed[0], needed[1]}),
                               MakeZip({needed[0], needed[1], needed[2], {"atmosphere/config/system_settings.ini", "x"}}),
                               MakeZip({needed[0], needed[1], needed[2], {"switch/../bootloader/x", "x"}}), MakeZip({needed[0], needed[1], needed[2]}, true)};
    for (const std::string &zip : bad) {
        files::Write(update::PackagePath(), zip);
        CHECK(update::Install(quiet) == update::Error::BadPackage);
        files::Read(module, &text);
        CHECK(text == "old module" && !files::Exists(std::string(paths::BluetoothModule) + "/exefs.nsp"));
    }

    files::Write(update::PackagePath(), package);
    files::Remove(update::PackagePath() + ".bak"); // Left by the test itself
    CHECK(update::Install(quiet) == update::Error::None);
    files::Read(module, &text);
    CHECK(text.size() > 100000);
    CHECK(!files::Exists(flag)); // The user had turned the USB module off
    CHECK(files::Exists(std::string(paths::BluetoothModule) + "/flags/boot2.flag")); // This one was not installed yet
    files::Read(paths::UsbConfig, &text);
    CHECK(text == settings);
    CHECK(files::List(paths::Update).empty() && files::List("/atmosphere/exefs_patches").size() == 3);

    // Power lost in the middle of the swap
    files::Write(module, "old module");
    const std::string previous = std::string(paths::Update) + "/previous", app = "/switch/controller-manager.nro", extra = "/switch/.overlays/controller-manager.ovl";
    files::MakeDirectories(files::Parent(previous + module));
    files::Rename(module, previous + module);
    files::Write(module, "new module");
    files::Write(app, "current app");
    files::MakeDirectories(files::Parent(extra));
    files::Write(extra, "new overlay");
    files::Write(std::string(paths::Update) + "/journal.txt", "R " + module + "\nN " + extra + "\nR " + app + "\n");
    CHECK(update::RecoverInterrupted());
    files::Read(module, &text);
    CHECK(text == "old module" && !files::Exists(extra));
    files::Read(app, &text);
    CHECK(text == "current app" && !update::RecoverInterrupted());
}

int main(int argc, char **argv) {
    if (argc < 4)
        return 2;
    const std::string config = ReadOutside(argv[2]), package = ReadOutside(argv[3]);
    CHECK(!config.empty() && !package.empty());
    if (argc > 4) {
        update::Release release;
        CHECK(update::ParseRelease(ReadOutside(argv[4]), &release) == update::Error::None);
        CHECK(release.sha256 == Sha(package) && release.size == package.size());
        printf("GitHub reply: %s, %s\n", release.tag.c_str(), release.url.c_str());
    }
    files::SetRoot(argv[1]);
    TestIni();
    TestVersionShaJson();
    TestRemap(config);
    TestBackup();
    TestReport();
    TestUpdate(package);
    printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures != 0;
}
