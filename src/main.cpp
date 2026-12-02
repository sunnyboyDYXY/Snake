#include "display.h"
#include "game.h"
#include "input.h"
#include "map.h"

#include <cctype>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <new>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

using namespace snake;
using enum map::Direction;

namespace {

bool IsOpposite(map::Direction A, map::Direction B) {
  return (static_cast<int>(A) + 2) % 4 == static_cast<int>(B);
}

bool KeyToDirection(int LowerKey, map::Direction &Out) {
  switch (LowerKey) {
  case 'w':
    Out = map::Direction::UP;
    return true;
  case 'a':
    Out = map::Direction::LEFT;
    return true;
  case 's':
    Out = map::Direction::DOWN;
    return true;
  case 'd':
    Out = map::Direction::RIGHT;
    return true;
  default:
    return false;
  }
}

std::string ResolveMapPath(int argc, char **argv) {
  if (argc > 1 && argv[1] != nullptr) {
    return argv[1];
  }

  std::vector<std::filesystem::path> Candidates;
  Candidates.emplace_back("maps/training.snake");

  if (argc > 0 && argv[0] != nullptr) {
    std::error_code Ec;
    const auto ExePath =
        std::filesystem::weakly_canonical(std::filesystem::path(argv[0]), Ec);
    if (!Ec) {
      const auto Dir = ExePath.parent_path();
      Candidates.push_back(Dir / "maps" / "training.snake");
      Candidates.push_back(Dir / ".." / "maps" / "training.snake");
      Candidates.push_back(Dir / ".." / ".." / "maps" / "training.snake");
    }
  }

  // 兼容旧版把地图放在工作目录下的情况。
  Candidates.emplace_back("training.snake");

  for (const auto &Candidate : Candidates) {
    std::error_code Ec;
    if (std::filesystem::exists(Candidate, Ec) && !Ec) {
      return Candidate.string();
    }
  }

  return "maps/training.snake";
}

bool DisplayMenu(display::Screen &Screen, game::Game &Game,
                 game::Status LastStatus) {
  auto &Listener = Game.getListener();

  std::string Tmp = "按1开始游戏，按q退出游戏\x1b[K\n";

  if (LastStatus != game::Status::Valid) {
    Tmp += "上次游戏：";
    switch (LastStatus) {
    case game::Status::Success:
      Tmp += "胜利";
      break;
    case game::Status::Invalid:
      Tmp += "失败";
      break;
    case game::Status::Quit:
      Tmp += "主动退出";
      break;
    default:
      break;
    }
    Tmp += "\x1b[K\n";

    Tmp += "分数：" + std::to_string(Game.getScore()) + "  吃食数：" +
           std::to_string(Game.getEaten()) + "  步数：" +
           std::to_string(Game.getStep()) + "\x1b[K\n";

    if (LastStatus == game::Status::Invalid && Listener.checkFatalError()) {
      Tmp += "失败原因：" + Listener.getErrorString() + "\x1b[K\n";
    }
  }

  // 上一局/上一张地图的错误已经在菜单里显示过，这里清掉再重新加载地图。
  Listener.clear();
  Screen.display(Tmp);

  Game.refresh();

  if (Listener.checkFatalError()) {
    Screen.display("地图加载失败：" + Listener.getErrorString());
    Listener.clear();
    return false;
  }

  return true;
}

bool MainLoop(const std::string &FilePath) {
  display::Screen Screen{};
  error::ErrorListener Listener{};
  game::Game Game(FilePath, Listener);
  input::KeyInput Input{};

  if (Listener.checkFatalError()) {
    Screen.display("地图加载失败：" + Listener.getErrorString());
    Listener.clear();
    return false;
  }

  bool Paused = false;
  bool Gaming = false;
  game::Status LastStatus = game::Status::Valid;

  auto Interval = std::chrono::milliseconds(Game.getMap().IntervalMs);

  while (true) {
    if (!Gaming) {
      if (!DisplayMenu(Screen, Game, LastStatus)) {
        return false;
      }

      // 重新加载地图后同步最新间隔（地图文件中可配置）。
      Interval = std::chrono::milliseconds(Game.getMap().IntervalMs);

      bool Start = false;
      bool Exit = false;

      while (!Start && !Exit) {
        std::this_thread::sleep_for(Interval);

        // 一次把缓冲区内所有按键取完，避免某个键被吞掉。
        for (int Key = Input.getKey(); Key != -1; Key = Input.getKey()) {
          if (Key == -2) { // 方向键等扩展键
            continue;
          }
          const int Lower = std::tolower(static_cast<unsigned char>(Key));
          if (Lower == '1') {
            Start = true;
            break;
          }
          if (Lower == 'q') {
            Exit = true;
            break;
          }
        }
      }

      if (Exit) {
        return true;
      }

      Paused = false;
      LastStatus = game::Status::Valid;
      Gaming = true;
      continue;
    }

    while (Gaming) {
      Screen.display(display::toString(Game));
      std::this_thread::sleep_for(Interval);

      const map::Direction Current =
          Game.getMap().Snake.Pos.empty()
              ? map::Direction::UP
              : Game.getMap().Snake.Pos.front().Direction;

      map::Direction Requested = Current;
      bool HasRequest = false;
      bool Quit = false;

      // 每个时间间隔只采用第一个合法转向请求；
      // 非法键、反向请求忽略且不占用合法转向名额。
      for (int Key = Input.getKey(); Key != -1; Key = Input.getKey()) {
        if (Key == -2) { // 方向键等扩展键
          continue;
        }

        const int Lower = std::tolower(static_cast<unsigned char>(Key));

        if (Lower == 'q') {
          Quit = true;
          break;
        }

        if (Lower == 'p') {
          Paused = !Paused;
          continue;
        }

        if (Paused) {
          continue; // 暂停期间不接受转向
        }

        map::Direction Direction;
        if (!KeyToDirection(Lower, Direction)) {
          continue;
        }

        if (IsOpposite(Current, Direction)) {
          continue; // 掉头请求忽略，蛇仍按原方向走
        }

        if (!HasRequest) {
          Requested = Direction;
          HasRequest = true;
        }
      }

      if (Quit) {
        LastStatus = game::Status::Quit;
        Gaming = false;
        break;
      }

      if (Paused) {
        continue;
      }

      if (Game.getMap().Snake.Pos.empty()) {
        LastStatus = game::Status::Invalid;
        Gaming = false;
        break;
      }

      LastStatus = Game.advance(Requested);

      if (LastStatus != game::Status::Valid) {
        // 把造成碰撞/胜利的最后一步显示出来，再回菜单。
        Screen.display(display::toString(Game));
        Gaming = false;
        break;
      }
    }
  }
}

} // namespace

int main(int argc, char **argv) {
  try {
    const std::string FilePath = ResolveMapPath(argc, argv);
    return MainLoop(FilePath) ? 0 : 1;
  } catch (const std::bad_alloc &) {
    // Screen/KeyInput 的析构会随栈展开执行，光标和终端状态会被恢复。
    std::fputs("内存分配失败\n", stderr);
    return 1;
  }
}
