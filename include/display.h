#pragma once

#include <string>
#include <vector>

namespace snake {

// Forward reference
namespace map {
struct Point;
struct GameMap;
} // namespace map

namespace display {

class MapString {
  std::vector<std::string> Content;

public:
  MapString(int Width, int Height) {
    Content.resize(Width, std::string(Height, '.'));
  }

  std::string toString(char Interval = '\n') {
    std::string Temp;
    for (const auto &I : Content) {
      Temp += I;
    }
    return Temp; // NRVO 优化
  }

  std::string &operator[](size_t Index) { return Content[Index]; }
  const std::string &operator[](size_t Index) const { return Content[Index]; }

  char &operator[](map::Point Pos);
  const char &operator[](map::Point Pos) const;
};

std::string toString(map::GameMap &Map);
void print(const std::string &Str);

} // namespace display

} // namespace snake
