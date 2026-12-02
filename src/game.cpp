#include "game.h"

namespace snake {

namespace game {

Status Game::advance(map::Direction Direction) {
  Map.Snake.Pos.begin()->Direction = Direction;
  return update();
}

Status Game::update() {
  ++Score;
  if (checkWall() || checkSelf()) {
    return Invalid;
  }

  bool EatFood = false;
  if (checkFood()) {
    Score += 10;
    EatFood = true;
  }

  Map.Snake.advance();
  if (EatFood) {
    Map.Snake.addLength();
    if (checkSuccess()) {
      return Success;
    }
  } // 若没吃到食物，必定有空间生成食物，不需要判定

  return Valid;
}

Game::Game(const std::string &FileName, error::ErrorListener &Listener)
    : Listener(Listener), Map(FileName, Listener) {}

} // namespace game

} // namespace snake
