#pragma once

#ifdef _WIN32
#include <conio.h>
#else
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace snake {

namespace input {

class KeyInput {

#ifndef _WIN32
  termios Saved{};
  bool OK = false;
#endif

public:
#ifndef _WIN32
  KeyInput() {
    if (!isatty(STDIN_FILENO))
      return; // 重定向时不进原始模式
    if (tcgetattr(STDIN_FILENO, &Saved) != 0)
      return;
    termios T = Saved;
    T.c_lflag &= ~(ICANON | ECHO | ISIG); // 关行缓冲/回显/Ctrl+C 信号
    T.c_cc[VMIN] = 1;
    T.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, &T);
    OK = true;
  }

  ~KeyInput() {
    if (OK)
      tcsetattr(STDIN_FILENO, TCSANOW, &Saved); // 恢复终端
  }
#endif
  KeyInput(const KeyInput &) = delete;
  KeyInput &operator=(const KeyInput &) = delete;

  int getKey() {
#ifdef _WIN32
    if (!_kbhit())
      return -1;
    int C = _getch();
    if (C == 0 || C == 0xE0) {
      _getch();
      return -2;
    } // 吃掉扩展键第二字节
    return C;
#else
    pollfd P{STDIN_FILENO, POLLIN, 0};
    if (poll(&P, 1, 0) <= 0 || !(P.revents & POLLIN))
      return -1;
    unsigned char C;
    if (read(STDIN_FILENO, &C, 1) != 1)
      return -1;
    return C;
#endif
  }
};

} // namespace input

} // namespace snake
