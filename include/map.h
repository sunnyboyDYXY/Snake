#pragma once

#include "error.h"
#include <string>
#include <vector>

namespace snake {

namespace map {

struct Point {
  int X;
  int Y;

  Point operator+(const Point &Other) { return {X + Other.X, Y + Other.Y}; }

  Point operator+=(const Point &Other) { return {X += Other.X, Y += Other.Y}; }

  bool operator==(const Point &Other) const {
    return (X == Other.X && Y == Other.Y);
  }
};

enum Direction {
  UP = 0,
  LEFT,
  DOWN,
  RIGHT,
};

struct Position {
  Point Pnt;
  Direction Direction;

  void advance();
};

struct Snake {
  std::vector<Position> Pos;
  Position LastPos;

  void advance();
  void addLength();
};

/*
 * 地图数据。
 * terrain 使用一维动态数组保存二维地图：
 * terrain[y * width + x]
 * snake[0] 是蛇头，后面依次是身体和蛇尾。
 */
struct GameMap {
  int Width;
  int Height;
  int GoalFood;
  int IntervalMs;

  int InitialLength;
  Direction InitialDirection;

  Snake Snake;
  Point Food;

  std::vector<Point> Blocks; // 墙

private:
  error::ErrorListener &Listener;

public:
  GameMap(const std::string &FileName, error::ErrorListener &Listener);

  bool isWall(const Point &P) const {
    for (const auto &B : Blocks) {
      if (B == P) {
        return true;
      }
    }
    return false;
  }

  bool isSnake(const Point &P) const {
    for (const auto &B : Snake.Pos) {
      if (B.Pnt == P) {
        return true;
      }
    }
    return false;
  }

  bool isFood(const Point &P) const { return Food == P; }

  bool isEmpty(const Point &P) const {
    return !isWall(P) && !isSnake(P) && !isFood(P);
  }

  bool placeFood() {
    for (int X = 0; X < Width; ++X) {
      for (int Y = 0; Y < Height; ++Y) {
        if (isEmpty({X, Y})) {
          Food = {X, Y};
          return true;
        }
      }
    }
    return false;
  }
};

} // namespace map

} // namespace snake
