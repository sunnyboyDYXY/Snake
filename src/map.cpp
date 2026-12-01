#include "map.h"

#include <fstream>

namespace snake {
namespace map {

void Snake::addLength() {
    pos.push_back(last_pos);
}

void Position::advance() {
    constexpr Point directions[] = {
        {0, 1},
        {-1, 1},
        {0, -1},
        {1, 0}
    };

    point += directions[direction];
}

void Snake::advance() {
    for (auto &i: pos) {
        i.advance();
    }

    const int n = pos.size();
    for (int i = n; i; --i) {
        pos[i].direction = pos[i - 1].direction;
    }
}

GameMap::GameMap(const std::string &file_name) {
    std::ifstream file{file_name};

    if (!file) {
        // TODO 无法打开文件
        return;
    }
}

} // namespace map
} // namespace snake