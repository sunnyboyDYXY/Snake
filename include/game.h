#pragma once

#include "map.h"

namespace snake {

namespace game {

enum Status { Valid, Invalid, Success };

/*
 * 整体判定顺序：
 *   分数+1
 *   判定头是否撞墙
 *   判定头是否撞到自身
 *   判定头是否撞食物（分数+10）
 *   前进一步，若之前撞到食物则延长一格
 *   判断是否有空间生成食物
 */
class Game {
public:
  Status advance(map::Direction Direction);
  int getScore() { return Score; }
  Game(const std::string &FileName, error::ErrorListener &Listener);

  map::GameMap &getMap() { return Map; }

private:
  error::ErrorListener &Listener;
  map::GameMap Map;
  int Score;

  Status update();

  map::Point getNextHead() {
    auto Head = *Map.Snake.Pos.begin();
    Head.advance();
    return Head.Pnt;
  }

  bool checkWall() { return Map.isWall(getNextHead()); }

  bool checkSelf() {
    auto Head = getNextHead();
    return Map.isSnake(Head) ||
           Map.Snake.Pos.back().Pnt == Head; // 允许进入旧尾格
  }

  bool checkFood() { return Map.isFood(getNextHead()); }

  bool checkSuccess() { return !Map.placeFood(); }
};

} // namespace game

} // namespace snake
