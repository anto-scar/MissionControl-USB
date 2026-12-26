#include "files.hpp"

#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <algorithm>
#include <cstdio>

namespace files {

namespace {
std::string g_root;

int MakeDirectory(const std::string &real) {
#ifdef _WIN32
    return mkdir(real.c_str());
#else
    return mkdir(real.c_str(), 0777);
#endif
}
} // namespace

void SetRoot(const std::string &root) { g_root = root; }
std::string Real(const std::string &path) { return g_root + path; }

bool Exists(const std::string &path) {
    struct stat st;
    return stat(Real(path).c_str(), &st) == 0;
}

bool IsDirectory(const std::string &path) {
    struct stat st;
    return stat(Real(path).c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

bool Read(const std::string &path, std::string *out) {
    out->clear();
    FILE *file = fopen(Real(path).c_str(), "rb");
    if (!file)
        return false;
    char buffer[8192];
    size_t count;
    while ((count = fread(buffer, 1, sizeof(buffer), file)) > 0)
        out->append(buffer, count);
    const bool ok = !ferror(file);
    fclose(file);
    return ok;
}

bool Write(const std::string &path, const std::string &content) {
    const std::string temporary = path + ".tmp";
    const std::string previous = path + ".bak";

    FILE *file = fopen(Real(temporary).c_str(), "wb");
    if (!file)
        return false;
    const bool written = fwrite(content.data(), 1, content.size(), file) == content.size();
    if ((fclose(file) != 0) || !written) {
        Remove(temporary);
        return false;
    }

    Remove(previous);
    const bool existed = Exists(path);
    if (existed && !Rename(path, previous))
        return false;
    if (!Rename(temporary, path)) {
        if (existed)
            Rename(previous, path);
        return false;
    }
    return true;
}

bool Copy(const std::string &from, const std::string &to) {
    std::string content;
    return Read(from, &content) && MakeDirectories(Parent(to)) && Write(to, content) && (Remove(to + ".bak"), true);
}

bool Rename(const std::string &from, const std::string &to) { return rename(Real(from).c_str(), Real(to).c_str()) == 0; }
bool Remove(const std::string &path) { return remove(Real(path).c_str()) == 0; }

bool RemoveTree(const std::string &path) {
    if (!Exists(path))
        return true;
    if (!IsDirectory(path))
        return Remove(path);
    for (const std::string &name : List(path))
        if (!RemoveTree(path + "/" + name))
            return false;
    return rmdir(Real(path).c_str()) == 0;
}

bool MakeDirectories(const std::string &path) {
    if (path.empty() || path == "/" || IsDirectory(path))
        return true;
    return MakeDirectories(Parent(path)) && (MakeDirectory(Real(path)) == 0 || IsDirectory(path));
}

std::string Parent(const std::string &path) {
    const size_t slash = path.find_last_of('/');
    return slash == std::string::npos ? "" : path.substr(0, slash);
}

std::vector<std::string> List(const std::string &path) {
    std::vector<std::string> names;
    DIR *directory = opendir(Real(path).c_str());
    if (!directory)
        return names;
    while (const dirent *entry = readdir(directory)) {
        const std::string name = entry->d_name;
        if (name != "." && name != "..")
            names.push_back(name);
    }
    closedir(directory);
    std::sort(names.begin(), names.end());
    return names;
}

} // namespace files
