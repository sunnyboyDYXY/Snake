#pragma once

#include <string>

namespace snake {

// Forward reference
namespace map {
struct GameMap;
} // namespace map

namespace display {

void to_string(map::GameMap &map);
void print(const std::string &str);

} // namespace display

} // namespace snake