#include "display.h"
#include "map.h"

namespace snake {

namespace display {

char &MapString::operator[](map::Point Pos) {
  return this->operator[](Pos.x)[Pos.y];
}

const char &MapString::operator[](map::Point Pos) const {
  return this->operator[](Pos.x)[Pos.y];
}

std::string toString(map::GameMap &Map) {
  MapString Str(Map.width, Map.height);

  for (auto &I : Map.blocks) {
    Str[I] = '#';
  }

  for (auto &I : Map.snake.pos) {
    Str[I.point] = 'o';
  }

  Str[Map.snake.pos.begin()->point] = 'H';
  return Str.toString();
}

void print(const std::string &Str) {
  // TODO
}

} // namespace display

} // namespace snake
