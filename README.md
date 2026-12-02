# 贪吃蛇（Snake）

实时终端贪吃蛇大作业。程序读取固定地图 `maps/training.snake`，按文件配置的间隔自动前进；吃到食物增长、加分，撞墙/越界/撞到自身结束，达到目标吃食数或占满可用区域获胜。

## 系统与编译器

- Windows 11 / Linux（WSL 亦可）
- CMake ≥ 3.20
- 支持 C++20 的编译器（本项目使用 C++20；验证环境：MinGW-w64 g++ 13.2、WSL clang++ 18）

实时输入为平台适配代码：

- Windows：`conio.h` 的 `_kbhit()` / `_getch()`，并开启控制台 ANSI 转义（VT）支持；
- POSIX/Linux：`poll()` + `termios` 原始模式。

地图行尾同时接受 LF 与 CRLF。

## 构建与运行

在项目根目录执行：

```sh
cmake -S . -B build
cmake --build build
```

运行：

```sh
# 从项目根目录运行（推荐）
./build/src/snake_game

# Windows 下可执行文件带 .exe
build\src\snake_game.exe

# 也可以显式指定地图
./build/src/snake_game maps/training.snake
```

不带参数时，程序会依次尝试：工作目录下的 `maps/training.snake`、可执行文件附近的 `maps/training.snake`、项目根目录下的 `maps/training.snake`、以及旧版的 `training.snake`。CMake 配置时也会把 `maps/` 复制到构建目录。

## 操作

| 按键 | 功能 |
| --- | --- |
| W / A / S / D | 请求向上 / 左 / 下 / 右转向，不区分大小写 |
| P | 暂停 / 继续 |
| Q | 结束本局，返回菜单 |
| 菜单 1 | 开始游戏 |
| 菜单 q | 退出程序 |

规则要点：

- 无按键时沿当前方向自动前进；
- 每个时间间隔只采用第一个合法转向请求，非法键和掉头请求忽略；
- 暂停期间不移动、不接受转向，但 Q 仍可退出；
- 结束或按 Q 后回到菜单，可重新开始；重新开始会重新加载同一地图并恢复初始蛇、食物、分数和步数。

## 核心结构

```text
include/
  map.h      地图、坐标、方向、蛇身与食物状态
  game.h     游戏状态更新与结束判定
  display.h  MapString 与终端 Screen
  input.h    非阻塞按键读取（平台适配）
  error.h    错误监听器
src/
  main.cpp   菜单/游戏主循环、输入状态机、地图路径解析
  map.cpp    地图文件解析、RLE 解码与校验
  game.cpp   单步更新、碰撞、增长、胜利与食物生成
  display.cpp 地图/分数/食物渲染
maps/
  training.snake
tests/
  test_core.cpp 核心逻辑与显示测试
```

坐标约定：地图左上角为 `(0,0)`，x 向右、y 向下。

## 地图格式

```text
SNAKE 1
width height goal interval_ms
length direction
x0 y0 x1 y1 ...            # 从蛇头到蛇尾，共 length 对
foodX foodY
RLE 地形行 × height
```

地形行由若干 `E<数量>` / `W<数量>` 组成；`E` 为空地，`W` 为墙。程序会校验版本、字段数量、尺寸范围、目标吃食数、间隔、蛇身坐标连续性与重叠、初始方向、蛇/食物/墙的占用冲突、RLE 计数、行宽以及文件尾部多余内容。

## 测试

```sh
ctest --test-dir build --output-on-failure
```

测试覆盖：

- 初始状态、单步移动、吃食增长；
- 掉头请求忽略、撞墙、越界、自身碰撞；
- 旧尾格在普通移动中允许进入、增长时不允许；
- 食物按 y 优先顺序生成；
- 11 步获胜路径（分数 30、长度 6、头 `(2,1)`、无食物）；
- 吃完食物后无空位生成新食物时，按占满可用区域获胜；
- 重开恢复初始状态；
- 文件缺失、非法宽度、错误 RLE、运行时刷新失败；
- 显示不转置、食物可见、目标分数/蛇长/速度正确。

## 已实现功能与限制

- 实现任务书必做功能：实时自动移动、转向、吃食增长、墙/边界/自身碰撞、RLE 地图读取与校验、确定性食物生成、分数/目标判定、结束菜单与重开、核心逻辑测试。
- 未实现选做功能（随机食物、逐步加速、特殊食物、障碍物、排行榜、回放、BFS、撤销等）。
- 界面为 ANSI 终端界面；若 Windows 控制台不支持 VT 转义，建议使用 Windows Terminal。
- 程序只使用提交的单张 `maps/training.snake`，不提供地图列表或地图选择。
