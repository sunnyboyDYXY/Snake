#include "game.h"

namespace snake {

namespace game {

Game::Game(const std::string &FileName, error::ErrorListener &Listener)
    : Listener(Listener), Map(FileName, Listener) {}

} // namespace game

} // namespace snake
