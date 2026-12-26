#pragma once
#include <string>

namespace report {
std::string Build();                 // Versions, modules, options, controllers and both logs
bool Export(std::string *savedPath); // Writes it to the SD card
} // namespace report
