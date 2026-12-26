// Copies of the user's settings, one folder each.
#pragma once
#include <string>
#include <vector>

namespace backup {

std::vector<std::string> List(); // Most recent first
bool Create(const std::string &name);
bool Restore(const std::string &name);
bool Delete(const std::string &name);

} // namespace backup
