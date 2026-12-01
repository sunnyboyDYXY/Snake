#include "display.h"
#include "map.h"

namespace snake {

namespace display {

char &MapString::operator[](map::Point Pos) {
  return this->operator[](Pos.X)[Pos.Y];
}

const char &MapString::operator[](map::Point Pos) const {
  return this->operator[](Pos.X)[Pos.Y];
}

std::string toString(map::GameMap &Map) {
  MapString Str(Map.Width, Map.Height);

  for (auto &I : Map.Blocks) {
    Str[I] = '#';
  }

  for (auto &I : Map.Snake.Pos) {
    Str[I.Pnt] = 'o';
  }

  Str[Map.Snake.Pos.begin()->Pnt] = 'H';
  return Str.toString();
}

void print(const std::string &Str) {
  // TODO
}

} // namespace display

} // namespace snake
