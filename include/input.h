#pragma once

#ifdef _WIN32
#include <conio.h>
#else
#include <poll.h>
#include <termios.h>
#include <unistd.h>
#endif

namespace snake {

namespace input {} // namespace input

} // namespace snake
