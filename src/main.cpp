#include "display.h"
#include "game.h"
#include "input.h"

using namespace snake;

bool mainLoop(const std::string &FilePath) {
  display::Screen Screen{};
  error::ErrorListener Listener{};
  game::Game Game(FilePath, Listener);
  input::KeyInput Input{};

  while (true) {
  }

  return true;
}

int main(int argc, char **argv) {
  std::string FilePath;
  if (argc > 1) {
    FilePath = argv[1];
  } else {
    FilePath = "training.snake";
  }

  while (mainLoop(FilePath))
    ;
}
