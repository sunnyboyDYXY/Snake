#pragma once

#include "error.h"
#include <string>
#include <vector>

namespace snake {

namespace map {

struct Point {
  int X;
  int Y;

  Point operator+(const Point &Other) const {
    return {X + Other.X, Y + Other.Y};
  }

  Point &operator+=(const Point &Other) {
    X += Other.X;
    Y += Other.Y;
    return *this;
  }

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
  Direction Direction = Direction::UP;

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
  int Width = 0;
  int Height = 0;
  int GoalFood = 0;
  int IntervalMs = 0;

  int InitialLength = 0;
  Direction InitialDirection = Direction::UP;

  Snake Snake;
  Point Food{-1, -1};
  bool HasFood = false;
  std::vector<Point> Blocks; // 墙

private:
  error::ErrorListener &Listener;
  std::string FileName;

public:
  GameMap(const std::string &FileName, error::ErrorListener &Listener);

  void refresh();

  bool isInside(const Point &P) const {
    return P.X >= 0 && P.X < Width && P.Y >= 0 && P.Y < Height;
  }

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

  bool isFood(const Point &P) const { return HasFood && Food == P; }

  bool isEmpty(const Point &P) const {
    return !isWall(P) && !isSnake(P) && !isFood(P);
  }

  // 胜利后没有待生成食物，用 HasFood == false 表示“无食物”。
  void clearFood() {
    HasFood = false;
    Food = {-1, -1};
  }

  bool placeFood() {
    // 题目要求：按 y 从小到大、同一行 x 从小到大选择第一个空位。
    for (int Y = 0; Y < Height; ++Y) {
      for (int X = 0; X < Width; ++X) {
        if (isEmpty({X, Y})) {
          Food = {X, Y};
          HasFood = true;
          return true;
        }
      }
    }
    clearFood();
    return false;
  }
};

} // namespace map

} // namespace snake
