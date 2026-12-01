#include "map.h"

#include <fstream>

namespace snake {
namespace map {

void Snake::addLength() { Pos.push_back(LastPos); }

void Position::advance() {
  constexpr Point Directions[] = {{0, 1}, {-1, 1}, {0, -1}, {1, 0}};

  Pnt += Directions[Direction];
}

void Snake::advance() {
  for (auto &I : Pos) {
    I.advance();
  }

  const int N = Pos.size();
  for (int I = N; I; --I) {
    Pos[I].Direction = Pos[I - 1].Direction;
  }
}

GameMap::GameMap(const std::string &FileName, error::ErrorListener &Listener)
    : Listener(Listener) {
  std::ifstream File{FileName};

  if (!File) {
    // TODO 无法打开文件
    return;
  }
}

} // namespace map
} // namespace snake
