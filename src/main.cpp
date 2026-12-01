#include "display.h"
#include "game.h"
#include "input.h"

using namespace snake;

int main(int argc, char **argv) {
  std::string FilePath;
  if (argc > 1) {
    FilePath = argv[1];
  } else {
    FilePath = "training.snake";
  }

  display::Screen Screen{};
  error::ErrorListener Listener{};
  game::Game Game(FilePath, Listener);
  input::KeyInput Input{};
}
