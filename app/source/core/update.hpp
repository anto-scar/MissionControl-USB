// Installs a release package. Everything is unpacked and checked before the first file on the SD card changes,
// and the files being replaced are kept aside, so a failure half way is rolled back.
#pragma once
#include <cstdint>
#include <functional>
#include <string>

namespace update {

constexpr const char *LatestReleaseUrl = "https://api.github.com/repos/anto-scar/MissionControl-USB/releases/latest";

struct Release {
    std::string tag;
    std::string url;
    std::string sha256;
    std::string notes;
    uint64_t size = 0;
};

enum class Error { None, BadReply, NoPackage, BadChecksum, BadPackage, SdCard };

Error ParseRelease(const std::string &json, Release *out);
std::string PackagePath();
Error Verify(const Release &release);
Error Install(const std::function<void(int done, int total)> &progress);
// Undoes an installation that was cut short (power loss). Call at start-up; true if there was one.
bool RecoverInterrupted();

} // namespace update
