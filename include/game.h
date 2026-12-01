#pragma once

#include "map.h"

namespace snake {

namespace game {

enum Status {
    Valid,
    Invalid,
    Success
};

class Game {
public:
    void advance(map::Direction direction);
    int getScore() { return score;  }
    Game(const std::string &file_name);

private:
    snake::map::GameMap map;
    int score;

    void updateScore();

    Status check();
    bool checkWall();
    bool checkSelf();
    bool checkFood();
    bool checkSuccess();
};

} // namespace game

} // namespace snake