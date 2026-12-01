#pragma once

#include <error.h>
#include <string>
#include <vector>

namespace snake {

namespace map {

/* 任务书规定的地图尺寸范围 */
const int MapMinWidth = 7;
const int MapMaxWidth = 40;
const int MapMinHeight = 5;
const int MapMaxHeight = 25;
const int MapMaxCells = (MapMaxWidth * MapMaxHeight);

struct Point {
  int X;
  int Y;

  Point operator+(const Point &Other) { return {X + Other.X, Y + Other.Y}; }

  Point operator+=(const Point &Other) { return {X += Other.X, Y += Other.Y}; }

  bool operator==(const Point &Other) { return (X == Other.X && Y == Other.Y); }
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
  // TODO 错误处理
  GameMap(const std::string &FileName, error::ErrorListener &Listener);
};

} // namespace map

} // namespace snake
