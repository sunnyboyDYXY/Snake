#include "map.h"
#include <cctype>
#include <fstream>
#include <new>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace snake {
namespace map {

void Snake::addLength() { Pos.push_back(LastPos); }

void Position::advance() {
  // 坐标系：x 向右、y 向下。
  constexpr Point Directions[] = {{0, -1}, {-1, 0}, {0, 1}, {1, 0}};
  Pnt += Directions[Direction];
}

void Snake::advance() {
  if (Pos.empty()) {
    return;
  }

  LastPos = Pos.back();

  for (auto &I : Pos) {
    I.advance();
  }

  // 每节身体沿前一节上一步的方向移动；这里把方向向后传递。
  // 注意从 N - 1 开始，N 会写到 vector 末尾之外。
  const int N = static_cast<int>(Pos.size());
  for (int I = N - 1; I > 0; --I) {
    Pos[I].Direction = Pos[I - 1].Direction;
  }
}

// ==========================================
// GameMap构造函数：读取地图文件并完成合法性检查
// ==========================================

GameMap::GameMap(const std::string &FileName, error::ErrorListener &Listener)
    : Listener(Listener), FileName(FileName) {
  refresh();
}

void GameMap::refresh() try {
  // 先清空全部状态，保证解析失败时不会留下上一局的蛇/墙。
  Width = 0;
  Height = 0;
  GoalFood = 0;
  IntervalMs = 0;
  InitialLength = 0;
  InitialDirection = Direction::UP;
  Snake.Pos.clear();
  Snake.LastPos = Position{};
  Blocks.clear();
  clearFood();

  std::ifstream File{FileName};

  // 错误报告函数
  auto Error = [&](const std::string &Message) {
    Listener.error(FileName + ": " + Message);
  };

  // 检查文件是否成功打开
  if (!File) {
    Error("无法打开文件");
    return;
  }

  std::string Line;

  // 读取一行数据，并处理Windows换行符
  auto ReadLine = [&](const std::string &Name) -> bool {
    if (!std::getline(File, Line)) {
      Error(Name + "缺失");
      return false;
    }

    if (!Line.empty() && Line.back() == '\r') {
      Line.pop_back();
    }

    return true;
  };

  // 将一行中的整数全部读取出来
  auto ReadNumbers = [](const std::string &Text,
                        std::vector<int> &Numbers) -> bool {
    std::istringstream SS(Text);
    int Number;

    while (SS >> Number) {
      Numbers.push_back(Number);
    }

    return SS.eof();
  };

  // ==========================================
  // 第一步：检查文件版本
  // ==========================================

  if (!ReadLine("第一行版本信息"))
    return;

  std::istringstream VersionStream(Line);

  std::string FileType;
  std::string Extra;
  int Version = 0;

  if (!(VersionStream >> FileType >> Version) || (VersionStream >> Extra) ||
      FileType != "SNAKE" || Version != 1) {

    Error("文件版本错误");
    return;
  }

  // ==========================================
  // 第二步：读取地图基本参数
  // 先解析到局部变量，校验通过后再写回成员。
  // ==========================================

  if (!ReadLine("第二行地图参数"))
    return;

  std::vector<int> Numbers;

  if (!ReadNumbers(Line, Numbers) || Numbers.size() != 4) {
    Error("地图参数数量错误");
    return;
  }

  const int NewWidth = Numbers[0];
  const int NewHeight = Numbers[1];
  const int NewGoalFood = Numbers[2];
  const int NewIntervalMs = Numbers[3];

  if (NewWidth < 7 || NewWidth > 40 || NewHeight < 5 || NewHeight > 25) {
    Error("地图尺寸不合法");
    return;
  }

  if (NewGoalFood < 1 || NewGoalFood > 50) {
    Error("目标吃食数不合法");
    return;
  }

  if (NewIntervalMs < 100 || NewIntervalMs > 1000) {
    Error("移动时间间隔不合法");
    return;
  }

  // ==========================================
  // 第三步：读取蛇的初始信息
  // ==========================================

  if (!ReadLine("第三行蛇的信息"))
    return;

  std::istringstream SnakeStream(Line);

  std::string DirectionText;
  int NewLength = 0;

  if (!(SnakeStream >> NewLength >> DirectionText) || (SnakeStream >> Extra) ||
      DirectionText.size() != 1) {
    Error("蛇的初始信息格式错误");
    return;
  }

  const char DirectionChar = DirectionText[0];

  if (NewLength < 3 || NewLength > NewWidth * NewHeight) {
    Error("蛇的初始长度不合法");
    return;
  }

  Direction NewInitialDirection = Direction::UP;

  switch (DirectionChar) {
  case 'W':
    NewInitialDirection = Direction::UP;
    break;
  case 'A':
    NewInitialDirection = Direction::LEFT;
    break;
  case 'S':
    NewInitialDirection = Direction::DOWN;
    break;
  case 'D':
    NewInitialDirection = Direction::RIGHT;
    break;
  default:
    Error("蛇的初始方向不合法");
    return;
  }

  // ==========================================
  // 第四步：读取蛇身坐标
  // ==========================================

  if (!ReadLine("第四行蛇身坐标"))
    return;

  Numbers.clear();

  if (!ReadNumbers(Line, Numbers) ||
      Numbers.size() != static_cast<std::size_t>(NewLength) * 2) {
    Error("蛇身坐标数量与蛇长不一致");
    return;
  }

  std::vector<Position> NewSnake;
  NewSnake.reserve(static_cast<std::size_t>(NewLength));

  for (int I = 0; I < NewLength; ++I) {
    const int X = Numbers[2 * I];
    const int Y = Numbers[2 * I + 1];

    if (X < 0 || X >= NewWidth || Y < 0 || Y >= NewHeight) {
      Error("蛇身坐标超出地图范围");
      return;
    }

    Position P;
    P.Pnt = {X, Y};
    P.Direction = NewInitialDirection;
    NewSnake.push_back(P);
  }

  // 检查蛇身是否重叠
  for (int I = 0; I < NewLength; ++I) {
    for (int J = I + 1; J < NewLength; ++J) {
      if (NewSnake[I].Pnt == NewSnake[J].Pnt) {
        Error("蛇身存在重叠");
        return;
      }
    }
  }

  // 检查蛇身是否连续
  for (int I = 1; I < NewLength; ++I) {
    const int DX = NewSnake[I].Pnt.X - NewSnake[I - 1].Pnt.X;
    const int DY = NewSnake[I].Pnt.Y - NewSnake[I - 1].Pnt.Y;

    if (!((DX == 1 || DX == -1) && DY == 0) &&
        !((DY == 1 || DY == -1) && DX == 0)) {
      Error("蛇身不连续");
      return;
    }
  }

  // 检查初始方向是否与身体指向蛇头的方向一致
  const int HeadDX = NewSnake[0].Pnt.X - NewSnake[1].Pnt.X;
  const int HeadDY = NewSnake[0].Pnt.Y - NewSnake[1].Pnt.Y;

  char ExpectedDirection = 'W';

  if (HeadDX == 1)
    ExpectedDirection = 'D';
  else if (HeadDX == -1)
    ExpectedDirection = 'A';
  else if (HeadDY == 1)
    ExpectedDirection = 'S';

  if (DirectionChar != ExpectedDirection) {
    Error("初始方向与蛇身方向不一致");
    return;
  }

  // 设置每一节蛇身的方向：每一节身体都指向它前面的一节
  NewSnake[0].Direction = NewInitialDirection;

  for (int I = 1; I < NewLength; ++I) {
    const int DX = NewSnake[I - 1].Pnt.X - NewSnake[I].Pnt.X;
    const int DY = NewSnake[I - 1].Pnt.Y - NewSnake[I].Pnt.Y;

    if (DX == 1)
      NewSnake[I].Direction = Direction::RIGHT;
    else if (DX == -1)
      NewSnake[I].Direction = Direction::LEFT;
    else if (DY == 1)
      NewSnake[I].Direction = Direction::DOWN;
    else
      NewSnake[I].Direction = Direction::UP;
  }

  // ==========================================
  // 第五步：读取食物坐标
  // ==========================================

  if (!ReadLine("食物坐标"))
    return;

  Numbers.clear();

  if (!ReadNumbers(Line, Numbers) || Numbers.size() != 2) {
    Error("食物坐标格式错误");
    return;
  }

  const Point NewFood{Numbers[0], Numbers[1]};

  if (NewFood.X < 0 || NewFood.X >= NewWidth || NewFood.Y < 0 ||
      NewFood.Y >= NewHeight) {
    Error("食物坐标超出地图范围");
    return;
  }

  // ==========================================
  // 第六步：读取并解码地图
  // ==========================================

  std::vector<Point> NewBlocks;

  for (int Y = 0; Y < NewHeight; ++Y) {
    if (!ReadLine("地图地形数据"))
      return;

    int I = 0; // 当前读取到字符串的位置
    int X = 0; // 当前地图的横坐标

    while (I < static_cast<int>(Line.size())) {
      const char Type = Line[I];
      if (Type != 'E' && Type != 'W') {
        Error("地图出现未知地形字符");
        return;
      }

      I++;

      if (I >= static_cast<int>(Line.size()) ||
          !std::isdigit(static_cast<unsigned char>(Line[I]))) {
        Error("地图缺少地形数量");
        return;
      }

      int Count = 0;
      while (I < static_cast<int>(Line.size()) &&
             std::isdigit(static_cast<unsigned char>(Line[I]))) {
        const int Digit = Line[I] - '0';
        // 防止数字过大
        if (Digit > NewWidth || Count > (NewWidth - Digit) / 10) {
          Error("地图数量过大");
          return;
        }

        Count = Count * 10 + Digit;
        I++;
      }

      if (Count == 0) {
        Error("地图数量不能为0");
        return;
      }

      if (Count > NewWidth - X) {
        Error("地图解码长度超过地图宽度");
        return;
      }

      if (Type == 'W') {
        for (int K = 0; K < Count; ++K) {
          NewBlocks.push_back({X + K, Y});
        }
      }

      X += Count;
    }

    if (X != NewWidth) {
      Error("地图解码长度与宽度不一致");
      return;
    }
  }

  // ==========================================
  // 第七步：检查蛇和食物与墙壁/彼此的关系
  // ==========================================

  auto IsWallInNewBlocks = [&NewBlocks](const Point &P) {
    for (const auto &B : NewBlocks) {
      if (B == P) {
        return true;
      }
    }
    return false;
  };

  for (const auto &P : NewSnake) {
    if (IsWallInNewBlocks(P.Pnt)) {
      Error("蛇身位于墙壁上");
      return;
    }
  }

  if (IsWallInNewBlocks(NewFood)) {
    Error("食物位于墙壁上");
    return;
  }

  for (const auto &P : NewSnake) {
    if (P.Pnt == NewFood) {
      Error("食物与蛇身重叠");
      return;
    }
  }

  const int EmptyCount =
      NewWidth * NewHeight - static_cast<int>(NewBlocks.size());
  if (NewLength > EmptyCount - 1) {
    Error("蛇身长度超过可用空地范围");
    return;
  }

  // ==========================================
  // 第八步：检查文件末尾
  // ==========================================

  while (std::getline(File, Line)) {
    if (Line.find_first_not_of(" \t\r\n") != std::string::npos) {
      Error("地图数据结束后存在多余内容");
      return;
    }
  }

  if (File.bad()) {
    Error("读取地图文件时发生错误");
    return;
  }

  // ==========================================
  // 第九步：全部校验通过，提交状态
  // ==========================================

  Width = NewWidth;
  Height = NewHeight;
  GoalFood = NewGoalFood;
  IntervalMs = NewIntervalMs;
  InitialLength = NewLength;
  InitialDirection = NewInitialDirection;

  Snake.Pos = std::move(NewSnake);
  Snake.LastPos = Snake.Pos.back();
  Blocks = std::move(NewBlocks);
  Food = NewFood;
  HasFood = true;
} catch (const std::bad_alloc &) {
  // 分配失败：清理状态并报告，不继续使用半初始化的地图。
  Width = 0;
  Height = 0;
  GoalFood = 0;
  IntervalMs = 0;
  InitialLength = 0;
  InitialDirection = Direction::UP;
  Snake.Pos.clear();
  Snake.LastPos = Position{};
  Blocks.clear();
  clearFood();
  Listener.error(FileName + ": 内存分配失败");
}

} // namespace map
} // namespace snake
