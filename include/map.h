#pragma once

#include <vector>
#include <string>

namespace snake {

namespace map {

/* 任务书规定的地图尺寸范围 */
const int MAP_MIN_WIDTH  = 7;
const int MAP_MAX_WIDTH  = 40;
const int MAP_MIN_HEIGHT = 5;
const int MAP_MAX_HEIGHT = 25;
const int MAP_MAX_CELLS  = (MAP_MAX_WIDTH * MAP_MAX_HEIGHT);

struct Point {
    int x;
    int y;

    Point operator+(const Point &other) {
        return {x + other.x, y + other.y};
    }

    Point operator+=(const Point &other) {
        return {x += other.x, y += other.y};
    }

    bool operator==(const Point &other) {
        return (x == other.x && y == other.y);
    }
};

enum Direction {
    UP = 0,
    LEFT,
    DOWN,
    RIGHT,
};

struct Position {
    Point point;
    Direction direction;

    void advance();
};

struct Snake {
    std::vector<Position> pos;
    Position last_pos;

    void advance();
    void addLength();
};


/*
 * 地图数据。
 * terrain 使用一维动态数组保存二维地图：
 * terrain[y * width + x]
 * snake[0] 是蛇头，后面依次是身体和蛇尾。
 */
struct GameMap{
    int width;
    int height;
    int goal_food;
    int interval_ms;

    int initial_length;
    Direction initial_direction;

    Snake snake;
    Point food;

    std::vector<Point> blocks; // 墙

    // TODO 错误处理
    GameMap(const std::string &file_name);
};

} // namespace map

} // namespace snake