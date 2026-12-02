#include "game.h"

namespace snake {

namespace game {

namespace {

bool IsValidDirection(map::Direction D) {
  const int Value = static_cast<int>(D);
  return Value >= static_cast<int>(map::Direction::UP) &&
         Value <= static_cast<int>(map::Direction::RIGHT);
}

bool IsOpposite(map::Direction A, map::Direction B) {
  return (static_cast<int>(A) + 2) % 4 == static_cast<int>(B);
}

} // namespace

Status Game::advance(map::Direction Request) {
  // 游戏结束后锁存状态，不再推进步数或改变蛇身。
  if (CurrentStatus != Valid) {
    return CurrentStatus;
  }

  if (Map.Snake.Pos.empty()) {
    Listener.error("蛇身状态为空，无法推进");
    CurrentStatus = Invalid;
    return Invalid;
  }

  const map::Direction Current = Map.Snake.Pos.front().Direction;
  map::Direction Effective = IsValidDirection(Request) ? Request : Current;

  // 掉头请求忽略，蛇继续按原方向移动，本步仍然有效。
  if (IsOpposite(Current, Effective)) {
    Effective = Current;
  }

  Map.Snake.Pos.front().Direction = Effective;
  return update();
}

Status Game::update() {
  ++Step;

  const map::Point Next = getNextHead();

  // 先检查边界，再访问地图；允许外圈不封墙的地图。
  if (!Map.isInside(Next)) {
    Listener.error("越界");
    CurrentStatus = Invalid;
    return Invalid;
  }

  if (Map.isWall(Next)) {
    Listener.error("撞墙");
    CurrentStatus = Invalid;
    return Invalid;
  }

  const bool EatFood = Map.isFood(Next);

  if (Map.isSnake(Next)) {
    const bool IsTail = Next == Map.Snake.Pos.back().Pnt;
    // 普通移动允许进入本步会腾空的旧尾格；
    // 增长时旧尾不腾空，不能使用尾部例外。
    if (!IsTail || EatFood) {
      Listener.error("撞到自身");
      CurrentStatus = Invalid;
      return Invalid;
    }
  }

  Map.Snake.advance();

  if (EatFood) {
    Score += 10;
    Map.Snake.addLength();

    // 旧食物已被蛇头吃掉；先判断目标，再尝试生成新食物。
    Map.clearFood();

    if (Score >= Map.GoalFood * 10) {
      CurrentStatus = Success;
      return Success;
    }

    if (!Map.placeFood()) {
      // 无空位生成食物，占满可用区域胜利。
      CurrentStatus = Success;
      return Success;
    }
  } // 没吃到食物时场上仍有食物，不需要生成。

  CurrentStatus = Valid;
  return Valid;
}

map::Point Game::getNextHead() {
  auto Head = Map.Snake.Pos.front();
  Head.advance();
  return Head.Pnt;
}

Game::Game(const std::string &FileName, error::ErrorListener &Listener)
    : Listener(Listener), Map(FileName, Listener) {
  if (Listener.checkFatalError()) {
    CurrentStatus = Invalid;
  }
}

} // namespace game

} // namespace snake
