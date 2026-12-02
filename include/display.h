#pragma once

#include <cstdio>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/ioctl.h>
#include <unistd.h>
#endif

namespace snake {

// Forward reference
namespace map {
struct Point;
struct GameMap;
} // namespace map

namespace game {
class Game;
} // namespace game

namespace display {

class MapString {
  // Content[Y] 是一行，长度为 Width。
  std::vector<std::string> Content;

public:
  MapString(int Width, int Height) {
    if (Width > 0 && Height > 0) {
      Content.assign(static_cast<std::size_t>(Height),
                     std::string(static_cast<std::size_t>(Width), '.'));
    }
  }

  std::string toString(char Interval = '\n',
                       const std::string &EndingString = "") {
    std::string Temp;
    for (std::size_t I = 0; I < Content.size(); ++I) {
      Temp += Content[I];
      Temp += "\x1b[K"; // 清到行尾
      if (I + 1 < Content.size() || !EndingString.empty()) {
        Temp += Interval; // 最后一行不加换行符（防闪烁）
      }
    }
    if (!EndingString.empty()) {
      Temp += EndingString;
    }
    return Temp; // NRVO 优化
  }

  std::string &operator[](std::size_t Index) { return Content[Index]; }
  const std::string &operator[](std::size_t Index) const {
    return Content[Index];
  }

  char &operator[](map::Point Pos);
  const char &operator[](map::Point Pos) const;
};

std::string toString(game::Game &Game);

class Screen {
public:
  Screen() {
#ifdef _WIN32
    HANDLE H = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD M = 0;
    if (H != INVALID_HANDLE_VALUE && GetConsoleMode(H, &M)) {
      SetConsoleMode(H, M | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    }
#endif
    std::fputs("\x1b[?25l", stdout); // 隐藏光标
    std::fflush(stdout);
  }

  ~Screen() {
    std::fputs("\x1b[0m\x1b[?25h\n", stdout); // 重置颜色 + 显示光标
    std::fflush(stdout);
  }

  Screen(const Screen &) = delete;
  Screen &operator=(const Screen &) = delete;

  void display(const std::string &Frame) {
    std::string Buf;
    Buf.reserve(1024);
    Buf += "\x1b[H";
    Buf += Frame;
    Buf += "\x1b[J";

    std::fwrite(Buf.data(), 1, Buf.size(), stdout);
    std::fflush(stdout);
  }
};

} // namespace display

} // namespace snake
