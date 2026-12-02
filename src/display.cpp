#include "display.h"
#include "game.h"
#include <sstream>

namespace snake {

namespace display {

char &MapString::operator[](map::Point Pos) {
  return this->operator[](static_cast<std::size_t>(Pos.Y))[Pos.X];
}

const char &MapString::operator[](map::Point Pos) const {
  return this->operator[](static_cast<std::size_t>(Pos.Y))[Pos.X];
}

std::string toString(game::Game &Game) {
  auto &Map = Game.getMap();
  MapString Str(Map.Width, Map.Height);

  for (const auto &I : Map.Blocks) {
    if (Map.isInside(I)) {
      Str[I] = '#';
    }
  }

  if (Map.HasFood && Map.isInside(Map.Food)) {
    Str[Map.Food] = '*';
  }

  for (const auto &I : Map.Snake.Pos) {
    if (Map.isInside(I.Pnt)) {
      Str[I.Pnt] = 'o';
    }
  }

  if (!Map.Snake.Pos.empty() && Map.isInside(Map.Snake.Pos.front().Pnt)) {
    Str[Map.Snake.Pos.front().Pnt] = 'H';
  }

  std::stringstream ScoreString;
  ScoreString << "score: " << Game.getScore()
              << "\ttarget score: " << Map.GoalFood * 10
              << "\tlength: " << Map.Snake.Pos.size()
              << "\tinterval: " << Map.IntervalMs << "ms";

  return Str.toString('\n', ScoreString.str());
}

} // namespace display

} // namespace snake
