#include "backup.hpp"

#include <algorithm>

#include "files.hpp"
#include "paths.hpp"

namespace backup {

namespace {

std::string Folder(const std::string &name) { return std::string(paths::Backups) + "/" + name; }
constexpr const char *Files[] = {paths::BluetoothConfig, paths::UsbConfig, paths::Settings};

bool CopyFolder(const std::string &from, const std::string &to) {
    for (const std::string &name : files::List(from))
        if (!files::Copy(from + "/" + name, to + "/" + name))
            return false;
    return true;
}

} // namespace

std::vector<std::string> List() {
    std::vector<std::string> names;
    for (const std::string &name : files::List(paths::Backups))
        if (files::Exists(Folder(name) + "/complete"))
            names.push_back(name);
    std::reverse(names.begin(), names.end());
    return names;
}

bool Create(const std::string &name) {
    const std::string folder = Folder(name);
    if (files::Exists(folder) && !files::RemoveTree(folder))
        return false;
    if (!files::MakeDirectories(folder))
        return false;
    for (const char *path : Files)
        if (files::Exists(path) && !files::Copy(path, folder + path))
            return false;
    if (!CopyFolder(paths::Remaps, folder + paths::Remaps))
        return false;
    return files::Write(folder + "/complete", "");
}

bool Restore(const std::string &name) {
    const std::string folder = Folder(name);
    if (!files::Exists(folder + "/complete"))
        return false;
    for (const char *path : Files)
        if (files::Exists(folder + path) && !files::Copy(folder + path, path))
            return false;
    // The saved originals of the remapped pads must match the restored configuration
    return files::RemoveTree(paths::Remaps) && CopyFolder(folder + paths::Remaps, paths::Remaps);
}

bool Delete(const std::string &name) { return !name.empty() && files::RemoveTree(Folder(name)); }

} // namespace backup
