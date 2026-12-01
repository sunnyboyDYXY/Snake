#pragma once

#include "map.h"

namespace snake {

namespace game {

enum Status { Valid, Invalid, Success };

class Game {
public:
  void advance(map::Direction Direction);
  int getScore() { return Score; }
  Game(const std::string &FileName);

private:
  snake::map::GameMap Map;
  int Score;

  void updateScore();

  Status check();
  bool checkWall();
  bool checkSelf();
  bool checkFood();
  bool checkSuccess();
};

} // namespace game

} // namespace snake
