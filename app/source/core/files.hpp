// File helpers. Paths are absolute ("/config/..."): on the console they refer to the SD card.
#pragma once
#include <functional>
#include <string>
#include <vector>

namespace files {

// Prepended to every path. Empty on the console; the PC tests point it at a temporary folder.
void SetRoot(const std::string &root);
std::string Real(const std::string &path);

bool Exists(const std::string &path);
bool IsDirectory(const std::string &path);
bool Read(const std::string &path, std::string *out);
// Writes to a temporary file and swaps it in only once complete: an interrupted write never loses the original.
bool Write(const std::string &path, const std::string &content);
bool Copy(const std::string &from, const std::string &to);
bool Rename(const std::string &from, const std::string &to);
bool Remove(const std::string &path);
bool RemoveTree(const std::string &path);
bool MakeDirectories(const std::string &path);
std::string Parent(const std::string &path);
std::vector<std::string> List(const std::string &path); // Sorted names, without "." and ".."

} // namespace files
