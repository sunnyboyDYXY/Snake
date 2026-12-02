#include "display.h"
#include "game.h"
#include "map.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>
#include <utility>
#include <vector>

#ifndef SNAKE_SOURCE_DIR
#define SNAKE_SOURCE_DIR "."
#endif

using namespace snake;

namespace {

int Failures = 0;

void Check(bool Condition, const char *Expression, int Line) {
  if (!Condition) {
    std::fprintf(stderr, "FAIL line %d: %s\n", Line, Expression);
    ++Failures;
  }
}

#define CHECK(Expression) Check((Expression), #Expression, __LINE__)

bool Same(const map::Point &A, const map::Point &B) {
  return A.X == B.X && A.Y == B.Y;
}

std::string TrainingMap() {
  return (std::filesystem::path(SNAKE_SOURCE_DIR) / "maps" / "training.snake")
      .string();
}

map::Position Pos(int X, int Y, map::Direction Direction) {
  map::Position P;
  P.Pnt = {X, Y};
  P.Direction = Direction;
  return P;
}

void SetSnake(game::Game &G, std::vector<map::Position> Positions) {
  auto &Map = G.getMap();
  Map.Snake.Pos = std::move(Positions);
  Map.Snake.LastPos = Map.Snake.Pos.back();
  Map.clearFood();
}

std::string WriteTempFile(const std::string &Name, const std::string &Content) {
  const auto Path = std::filesystem::temp_directory_path() / Name;
  std::ofstream File(Path, std::ios::binary | std::ios::trunc);
  File << Content;
  return Path.string();
}

// ---------------------------------------------------------------
// 5.1 核心测试案例
// ---------------------------------------------------------------

void TestInitialState() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  CHECK(!Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Valid);
  CHECK(G.getScore() == 0);
  CHECK(G.getEaten() == 0);
  CHECK(G.getStep() == 0);

  const auto &Map = G.getMap();
  CHECK(Map.Width == 9);
  CHECK(Map.Height == 7);
  CHECK(Map.GoalFood == 3);
  CHECK(Map.IntervalMs == 300);

  const auto &Snake = Map.Snake.Pos;
  CHECK(Snake.size() == 3u);
  CHECK(Same(Snake[0].Pnt, {3, 1}));
  CHECK(Same(Snake[1].Pnt, {2, 1}));
  CHECK(Same(Snake[2].Pnt, {1, 1}));
  CHECK(Snake[0].Direction == map::Direction::RIGHT);

  CHECK(Map.HasFood);
  CHECK(Same(Map.Food, {5, 1}));
}

void TestOneStep() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);
  CHECK(G.getStep() == 1);
  CHECK(G.getScore() == 0);
  CHECK(G.getMap().Snake.Pos.size() == 3u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {4, 1}));
  CHECK(Same(G.getMap().Snake.Pos[1].Pnt, {3, 1}));
  CHECK(Same(G.getMap().Snake.Pos[2].Pnt, {2, 1}));
}

void TestEatFood() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);
  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);

  CHECK(G.getStep() == 2);
  CHECK(G.getScore() == 10);
  CHECK(G.getMap().Snake.Pos.size() == 4u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {5, 1}));
  CHECK(Same(G.getMap().Snake.Pos[3].Pnt, {2, 1}));
  CHECK(G.getMap().HasFood);
  CHECK(Same(G.getMap().Food, {1, 1})); // y 优先扫描
}

void TestReverseIgnored() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  // 当前向右，请求 A 为掉头：应忽略，仍向右走一格。
  CHECK(G.advance(map::Direction::LEFT) == game::Status::Valid);
  CHECK(!Listener.checkFatalError());
  CHECK(G.getStep() == 1);
  CHECK(G.getScore() == 0);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {4, 1}));
  CHECK(G.getMap().Snake.Pos[0].Direction == map::Direction::RIGHT);
}

void TestWallCollision() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  CHECK(G.advance(map::Direction::UP) == game::Status::Invalid);
  CHECK(Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Invalid);
  CHECK(G.getStep() == 1);
  CHECK(G.getScore() == 0);
  CHECK(G.getMap().Snake.Pos.size() == 3u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {3, 1}));
  CHECK(G.getMap().Snake.Pos[0].Direction == map::Direction::UP);

  // 结束后再推进也不应改变步数。
  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Invalid);
  CHECK(G.getStep() == 1);
}

void TestRunIntoRightWall() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  for (int I = 0; I < 4; ++I) {
    CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);
  }

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Invalid);
  CHECK(G.getStep() == 5);
  CHECK(G.getScore() == 10);
  CHECK(G.getMap().Snake.Pos.size() == 4u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {7, 1}));
}

void TestWinningPath() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  const map::Direction Sequence[] = {
      map::Direction::RIGHT, map::Direction::RIGHT, map::Direction::RIGHT,
      map::Direction::DOWN,  map::Direction::LEFT,  map::Direction::LEFT,
      map::Direction::LEFT,  map::Direction::LEFT,  map::Direction::LEFT,
      map::Direction::UP,    map::Direction::RIGHT,
  };

  for (int I = 0; I < 10; ++I) {
    CHECK(G.advance(Sequence[I]) == game::Status::Valid);
  }

  CHECK(G.advance(Sequence[10]) == game::Status::Success);
  CHECK(G.getStatus() == game::Status::Success);
  CHECK(G.getStep() == 11);
  CHECK(G.getScore() == 30);
  CHECK(G.getEaten() == 3);
  CHECK(G.getMap().Snake.Pos.size() == 6u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {2, 1}));
  CHECK(!G.getMap().HasFood);

  // 胜利状态下不应再推进。
  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Success);
  CHECK(G.getStep() == 11);

  // 胜利后地图上不应再画食物。
  const std::string Frame = display::toString(G);
  CHECK(Frame.find('*') == std::string::npos);
}

void TestFullBoardVictory() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  auto &Map = G.getMap();
  Map.Width = 7;
  Map.Height = 5;
  Map.GoalFood = 5; // 目标 50 分，本步只会得到 10 分
  Map.Blocks.clear();
  Map.Snake.Pos = {
      Pos(2, 2, map::Direction::RIGHT),
      Pos(1, 2, map::Direction::RIGHT),
      Pos(1, 3, map::Direction::UP),
  };
  Map.Snake.LastPos = Map.Snake.Pos.back();
  Map.Food = {3, 2};
  Map.HasFood = true;

  // 除蛇身和食物外全部设为墙；吃掉后没有空位生成新食物。
  for (int X = 0; X < Map.Width; ++X) {
    for (int Y = 0; Y < Map.Height; ++Y) {
      const map::Point P{X, Y};
      bool IsFree = false;
      for (const auto &S : Map.Snake.Pos) {
        if (S.Pnt == P) {
          IsFree = true;
        }
      }
      if (P == Map.Food) {
        IsFree = true;
      }
      if (!IsFree) {
        Map.Blocks.push_back(P);
      }
    }
  }

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Success);
  CHECK(G.getStep() == 1);
  CHECK(G.getScore() == 10);
  CHECK(G.getMap().Snake.Pos.size() == 4u);
  CHECK(!G.getMap().HasFood);
}

// ---------------------------------------------------------------
// 5.2 碰撞边界：旧尾格例外
// ---------------------------------------------------------------

void TestTailCellAllowedOnNormalMove() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  SetSnake(G, {
                  Pos(2, 2, map::Direction::UP),
                  Pos(2, 3, map::Direction::UP),
                  Pos(3, 3, map::Direction::LEFT),
                  Pos(3, 2, map::Direction::DOWN),
              });

  // 下一格 (3,2) 是旧尾格，普通移动应当允许进入。
  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);
  CHECK(!Listener.checkFatalError());
  CHECK(G.getStep() == 1);
  CHECK(G.getMap().Snake.Pos.size() == 4u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {3, 2}));
}

void TestTailCellBlockedWhenGrowing() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  // 增加一节尾部 (4,2) 后，(3,2) 不再是尾格，请求 D 应碰撞。
  SetSnake(G, {
                  Pos(2, 2, map::Direction::UP),
                  Pos(2, 3, map::Direction::UP),
                  Pos(3, 3, map::Direction::LEFT),
                  Pos(3, 2, map::Direction::DOWN),
                  Pos(4, 2, map::Direction::LEFT),
              });

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Invalid);
  CHECK(Listener.checkFatalError());
  CHECK(G.getStep() == 1);
  CHECK(G.getMap().Snake.Pos.size() == 5u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {2, 2}));
}

// ---------------------------------------------------------------
// 边界越界
// ---------------------------------------------------------------

void TestOutOfBounds() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  auto &Map = G.getMap();
  Map.Blocks.clear(); // 去掉外圈墙，测试纯边界
  SetSnake(G, {
                  Pos(6, 2, map::Direction::RIGHT),
                  Pos(5, 2, map::Direction::RIGHT),
                  Pos(4, 2, map::Direction::RIGHT),
              });

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid); // (7,2)
  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid); // (8,2)

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Invalid); // x=9
  CHECK(Listener.checkFatalError());
  CHECK(G.getStep() == 3);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {8, 2}));
}

// ---------------------------------------------------------------
// 食物生成顺序
// ---------------------------------------------------------------

void TestFoodSpawnOrder() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  auto &Map = G.getMap();
  Map.Width = 4;
  Map.Height = 4;
  Map.Blocks.clear();
  Map.Snake.Pos.clear();
  Map.clearFood();

  for (int X = 0; X < 4; ++X) {
    for (int Y = 0; Y < 4; ++Y) {
      if (!(X == 2 && Y == 1) && !(X == 1 && Y == 2)) {
        Map.Snake.Pos.push_back(Pos(X, Y, map::Direction::UP));
      }
    }
  }

  CHECK(Map.placeFood());
  // y 优先：y=1 行的 (2,1) 应先于 y=2 行的 (1,2)。
  CHECK(Same(Map.Food, {2, 1}));
}

// ---------------------------------------------------------------
// 重开与地图错误
// ---------------------------------------------------------------

void TestRefreshRestoresInitialState() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);
  CHECK(G.getStep() == 1);

  G.refresh();

  CHECK(!Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Valid);
  CHECK(G.getScore() == 0);
  CHECK(G.getStep() == 0);
  CHECK(G.getMap().Snake.Pos.size() == 3u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {3, 1}));
  CHECK(G.getMap().HasFood);
  CHECK(Same(G.getMap().Food, {5, 1}));
}

void TestRefreshAfterGameOver() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  CHECK(G.advance(map::Direction::UP) == game::Status::Invalid);
  CHECK(Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Invalid);

  G.refresh();

  CHECK(!Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Valid);
  CHECK(G.getScore() == 0);
  CHECK(G.getStep() == 0);
  CHECK(G.getMap().Snake.Pos.size() == 3u);
  CHECK(Same(G.getMap().Snake.Pos[0].Pnt, {3, 1}));
  CHECK(G.advance(map::Direction::RIGHT) == game::Status::Valid);
  CHECK(G.getStep() == 1);
}

void TestMissingFile() {
  error::ErrorListener Listener;
  const auto Path = std::filesystem::temp_directory_path() /
                    "snake_definitely_missing_map.snake";
  std::error_code Ec;
  std::filesystem::remove(Path, Ec);

  game::Game G(Path.string(), Listener);

  CHECK(Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Invalid);
  CHECK(G.getMap().Snake.Pos.empty());
}

void TestInvalidWidth() {
  const std::string Path =
      WriteTempFile("snake_bad_width.snake", "SNAKE 1\n"
                                             "1 5 1 100\n");

  error::ErrorListener Listener;
  game::Game G(Path, Listener);

  CHECK(Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Invalid);
  CHECK(G.getMap().Snake.Pos.empty());

  std::error_code Ec;
  std::filesystem::remove(Path, Ec);
}

void TestBrokenRle() {
  const std::string Path = WriteTempFile("snake_bad_rle.snake", "SNAKE 1\n"
                                                                "7 5 1 300\n"
                                                                "3 D\n"
                                                                "3 2 2 2 1 2\n"
                                                                "5 1\n"
                                                                "W6\n"
                                                                "W1E5W1\n"
                                                                "W1E5W1\n"
                                                                "W1E5W1\n"
                                                                "W7\n");

  error::ErrorListener Listener;
  game::Game G(Path, Listener);

  CHECK(Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Invalid);
  CHECK(G.getMap().Snake.Pos.empty());

  std::error_code Ec;
  std::filesystem::remove(Path, Ec);
}

void TestRefreshFailureLeavesSafeState() {
  const auto TempPath =
      std::filesystem::temp_directory_path() / "snake_refresh_test.snake";

  std::error_code Ec;
  std::filesystem::copy_file(TrainingMap(), TempPath,
                             std::filesystem::copy_options::overwrite_existing,
                             Ec);
  CHECK(!Ec);

  error::ErrorListener Listener;
  game::Game G(TempPath.string(), Listener);
  CHECK(!Listener.checkFatalError());

  // 运行时把地图改坏，再刷新；应报告错误且不留下旧蛇/旧墙。
  {
    std::ofstream File(TempPath, std::ios::binary | std::ios::trunc);
    File << "SNAKE 1\n"
            "1 5 1 100\n";
  }

  G.refresh();

  CHECK(Listener.checkFatalError());
  CHECK(G.getStatus() == game::Status::Invalid);
  CHECK(G.getMap().Snake.Pos.empty());
  CHECK(G.getMap().Blocks.empty());

  // 空状态下显示也不应崩溃。
  const std::string Frame = display::toString(G);
  CHECK(Frame.find("score: 0") != std::string::npos);

  std::filesystem::remove(TempPath, Ec);
}

// ---------------------------------------------------------------
// 显示：尺寸、食物、目标分数、蛇长、速度
// ---------------------------------------------------------------

void TestDisplayFrame() {
  error::ErrorListener Listener;
  game::Game G(TrainingMap(), Listener);

  const std::string Frame = display::toString(G);
  const std::string Escape = "\x1b[K";

  // 第一行应是地图顶边的 9 个墙（9×7 地图，不能被转置成 7 个字符）。
  const std::size_t FirstEscape = Frame.find(Escape);
  CHECK(FirstEscape != std::string::npos);
  CHECK(FirstEscape == 9u);
  CHECK(Frame.substr(0, FirstEscape) == "#########");

  // 地图应有 7 行。
  std::size_t Count = 0;
  std::size_t Position = 0;
  while ((Position = Frame.find(Escape, Position)) != std::string::npos) {
    ++Count;
    Position += Escape.size();
  }
  CHECK(Count == 7u);

  // 食物在 (5,1) 应显示为 '*'。
  CHECK(Frame.find('*') != std::string::npos);

  // 目标分数 = 目标吃食数 × 10；并显示蛇长和当前速度。
  CHECK(Frame.find("target score: 30") != std::string::npos);
  CHECK(Frame.find("length: 3") != std::string::npos);
  CHECK(Frame.find("interval: 300ms") != std::string::npos);
}

void Run(const char *Name, void (*Test)()) {
  const int Before = Failures;
  Test();
  std::printf("[%s] %s\n", Failures == Before ? "PASS" : "FAIL", Name);
}

} // namespace

int main() {
  Run("initial-state", TestInitialState);
  Run("one-step", TestOneStep);
  Run("eat-food", TestEatFood);
  Run("reverse-ignored", TestReverseIgnored);
  Run("wall-collision", TestWallCollision);
  Run("run-into-right-wall", TestRunIntoRightWall);
  Run("winning-path", TestWinningPath);
  Run("full-board-victory", TestFullBoardVictory);
  Run("tail-cell-allowed", TestTailCellAllowedOnNormalMove);
  Run("tail-cell-blocked-when-growing", TestTailCellBlockedWhenGrowing);
  Run("out-of-bounds", TestOutOfBounds);
  Run("food-spawn-order", TestFoodSpawnOrder);
  Run("refresh-restores-state", TestRefreshRestoresInitialState);
  Run("refresh-after-game-over", TestRefreshAfterGameOver);
  Run("missing-file", TestMissingFile);
  Run("invalid-width", TestInvalidWidth);
  Run("broken-rle", TestBrokenRle);
  Run("refresh-failure-safe-state", TestRefreshFailureLeavesSafeState);
  Run("display-frame", TestDisplayFrame);

  if (Failures != 0) {
    std::fprintf(stderr, "%d check(s) failed\n", Failures);
    return 1;
  }

  std::printf("all tests passed\n");
  return 0;
}
