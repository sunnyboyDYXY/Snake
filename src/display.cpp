#include "display.h"
#include "game.h"
#include <sstream>

namespace snake {

namespace display {

char &MapString::operator[](map::Point Pos) {
  return this->operator[](Pos.X)[Pos.Y];
}

const char &MapString::operator[](map::Point Pos) const {
  return this->operator[](Pos.X)[Pos.Y];
}

std::string toString(game::Game &Game) {
  auto &Map = Game.getMap();
  MapString Str(Map.Width, Map.Height);

  for (auto &I : Map.Blocks) {
    Str[I] = '#';
  }

  for (auto &I : Map.Snake.Pos) {
    Str[I.Pnt] = 'o';
  }

  Str[Map.Snake.Pos.begin()->Pnt] = 'H';

  std::stringstream ScoreString;
  ScoreString << "score: " << Game.getScore()
              << "\ttarget score: " << Map.GoalFood;

  return Str.toString('\n', ScoreString.str());
}

} // namespace display

} // namespace snake
