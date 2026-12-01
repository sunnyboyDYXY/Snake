
#include "map.h"
#include <fstream>
#include <sstream>
#include <cctype>
#include <cstddef>
#include <vector>
#include <string>

namespace snake {
namespace map {

// ==========================================
// GameMap构造函数：读取地图文件并完成合法性检查
// ==========================================

GameMap::GameMap(const std::string &FileName,
                 error::ErrorListener &Listener)
    : Width(0),
      Height(0),
      GoalFood(0),
      IntervalMs(0),
      InitialLength(0),
      InitialDirection(Direction::UP),
      Food{0, 0},
      Listener(Listener)
{
    std::ifstream File{FileName};

    // 错误报告函数
    auto Error = [&](const std::string& Message) {
        this->Listener.error(FileName + ": " + Message);
    };

    // 检查文件是否成功打开
    if (!File) {
        Error("无法打开文件");
        return;
    }

    std::string Line;

    // 读取一行数据，并处理Windows换行符
    auto ReadLine = [&](const std::string& Name) -> bool {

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
    auto ReadNumbers = [](const std::string& Text,
                          std::vector<int>& Numbers) -> bool {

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

    if (!ReadLine("第一行版本信息")) return;

    std::istringstream VersionStream(Line);

    std::string FileType;
    std::string Extra;
    int Version;

    if (!(VersionStream >> FileType >> Version) ||
        (VersionStream >> Extra) ||
        FileType != "SNAKE" || Version != 1) {

        Error("文件版本错误");
        return;
    }

    // ==========================================
    // 第二步：读取地图基本参数
    // ==========================================

    if (!ReadLine("第二行地图参数")) return;

    std::vector<int> Numbers;

    if (!ReadNumbers(Line, Numbers) || Numbers.size() != 4) {
        Error("地图参数数量错误");
        return;
    }

    // 直接写入成员变量
    Width = Numbers[0];
    Height = Numbers[1];
    GoalFood = Numbers[2];
    IntervalMs = Numbers[3];

    // 检查地图尺寸
    if (Width < 7 || Width > 40 ||
        Height < 5 || Height > 25) {

        Error("地图尺寸不合法");
        return;
    }

    // 检查目标食物数量
    if (GoalFood < 1 || GoalFood > 50) {
        Error("目标吃食数不合法");
        return;
    }

    // 检查移动时间间隔
    if (IntervalMs < 100 || IntervalMs > 1000) {
        Error("移动时间间隔不合法");
        return;
    }

    // ==========================================
    // 第三步：读取蛇的初始信息
    // ==========================================

    if (!ReadLine("第三行蛇的信息")) return;

    std::istringstream SnakeStream(Line);

    std::string DirectionText;

    if (!(SnakeStream >> InitialLength >> DirectionText) ||
        (SnakeStream >> Extra) ||
        DirectionText.size() != 1) {

        Error("蛇的初始信息格式错误");
        return;
    }

    char DirectionChar = DirectionText[0];

    // 检查蛇的初始长度
    if (InitialLength < 3 || InitialLength > Width * Height) {
        Error("蛇的初始长度不合法");
        return;
    }

    // 将文件中的方向字符转换成枚举类型
    switch (DirectionChar) {

        case 'W':
            InitialDirection = Direction::UP;
            break;

        case 'A':
            InitialDirection = Direction::LEFT;
            break;

        case 'S':
            InitialDirection = Direction::DOWN;
            break;

        case 'D':
            InitialDirection = Direction::RIGHT;
            break;

        default:
            Error("蛇的初始方向不合法");
            return;
    }

    // ==========================================
    // 第四步：读取蛇身坐标
    // 直接存入 Snake.Pos
    // ==========================================

    if (!ReadLine("第四行蛇身坐标")) return;

    Numbers.clear();

    if (!ReadNumbers(Line, Numbers) ||
        Numbers.size() != static_cast<std::size_t>(InitialLength * 2)) {

        Error("蛇身坐标数量与蛇长不一致");
        return;
    }

    Snake.Pos.clear();

    // 读取每一节蛇身的坐标
    for (int i = 0; i < InitialLength; i++) {

        int X = Numbers[2 * i];
        int Y = Numbers[2 * i + 1];

        // 检查坐标是否超出地图
        if (X < 0 || X >= Width ||
            Y < 0 || Y >= Height) {

            Error("蛇身坐标超出地图范围");
            return;
        }

        Position P;

        P.Pnt = {X, Y};
        P.Direction = InitialDirection;

        Snake.Pos.push_back(P);
    }

    // 检查蛇身是否重叠
    for (int i = 0; i < InitialLength; i++) {

        for (int j = i + 1; j < InitialLength; j++) {

            if (Snake.Pos[i].Pnt.X == Snake.Pos[j].Pnt.X &&
                Snake.Pos[i].Pnt.Y == Snake.Pos[j].Pnt.Y) {

                Error("蛇身存在重叠");
                return;
            }
        }
    }

    // 检查蛇身是否连续
    for (int i = 1; i < InitialLength; i++) {

        int DX = Snake.Pos[i].Pnt.X - Snake.Pos[i - 1].Pnt.X;
        int DY = Snake.Pos[i].Pnt.Y - Snake.Pos[i - 1].Pnt.Y;

        if (!((DX == 1 || DX == -1) && DY == 0) &&
            !((DY == 1 || DY == -1) && DX == 0)) {

            Error("蛇身不连续");
            return;
        }
    }

    // 检查初始方向是否与身体指向蛇头的方向一致
    int HeadDX = Snake.Pos[0].Pnt.X - Snake.Pos[1].Pnt.X;
    int HeadDY = Snake.Pos[0].Pnt.Y - Snake.Pos[1].Pnt.Y;

    char ExpectedDirection;

    if (HeadDX == 1)
        ExpectedDirection = 'D';

    else if (HeadDX == -1)
        ExpectedDirection = 'A';

    else if (HeadDY == 1)
        ExpectedDirection = 'S';

    else
        ExpectedDirection = 'W';

    if (DirectionChar != ExpectedDirection) {

        Error("初始方向与蛇身方向不一致");
        return;
    }

    // 设置每一节蛇身的方向
    // 每一节身体都指向它前面的一节
    Snake.Pos[0].Direction = InitialDirection;

    for (int i = 1; i < InitialLength; i++) {

        int DX = Snake.Pos[i - 1].Pnt.X - Snake.Pos[i].Pnt.X;
        int DY = Snake.Pos[i - 1].Pnt.Y - Snake.Pos[i].Pnt.Y;

        if (DX == 1)
            Snake.Pos[i].Direction = Direction::RIGHT;

        else if (DX == -1)
            Snake.Pos[i].Direction = Direction::LEFT;

        else if (DY == 1)
            Snake.Pos[i].Direction = Direction::DOWN;

        else
            Snake.Pos[i].Direction = Direction::UP;
    }

    // ==========================================
    // 第五步：读取食物坐标
    // 直接存入 Food
    // ==========================================

    if (!ReadLine("食物坐标")) return;

    Numbers.clear();

    if (!ReadNumbers(Line, Numbers) || Numbers.size() != 2) {

        Error("食物坐标格式错误");
        return;
    }

    Food = {Numbers[0], Numbers[1]};

    // 检查食物坐标
    if (Food.X < 0 || Food.X >= Width ||
        Food.Y < 0 || Food.Y >= Height) {

        Error("食物坐标超出地图范围");
        return;
    }

    // ==========================================
    // 第六步：读取并解码地图
    // 将所有墙壁直接存入 Blocks
    // ==========================================

    Blocks.clear();

    for (int y = 0; y < Height; y++) {

        if (!ReadLine("地图地形数据")) return;

        int i = 0;  // 当前读取到字符串的位置
        int x = 0;  // 当前地图的横坐标

        while (i < static_cast<int>(Line.size())) {

            // 读取地形类型
            char Type = Line[i];

            if (Type != 'E' && Type != 'W') {

                Error("地图出现未知地形字符");
                return;
            }

            i++;

            // 判断后面是否有数字
            if (i >= static_cast<int>(Line.size()) ||
                !std::isdigit(static_cast<unsigned char>(Line[i]))) {

                Error("地图缺少地形数量");
                return;
            }

            // 读取数字
            int Count = 0;

            while (i < static_cast<int>(Line.size()) &&
                   std::isdigit(static_cast<unsigned char>(Line[i]))) {

                int Digit = Line[i] - '0';

                // 防止数字过大
                if (Digit > Width ||
                    Count > (Width - Digit) / 10) {

                    Error("地图数量过大");
                    return;
                }

                Count = Count * 10 + Digit;
                i++;
            }

            if (Count == 0) {

                Error("地图数量不能为0");
                return;
            }

            // 检查解码长度是否超过地图宽度
            if (Count > Width - x) {

                Error("地图解码长度超过地图宽度");
                return;
            }

            // 如果是墙，将墙的坐标存入 Blocks
            if (Type == 'W') {

                for (int k = 0; k < Count; k++) {

                    Point P = {x + k, y};

                    Blocks.push_back(P);
                }
            }

            // 更新横坐标
            x += Count;
        }

        // 检查当前行解码后的长度
        if (x != Width) {

            Error("地图解码长度与宽度不一致");
            return;
        }
    }

    // ==========================================
    // 第七步：检查蛇和食物是否与墙壁重叠
    // ==========================================

    // 判断一个坐标是否为墙
    auto IsWall = [&](const Point& P) -> bool {

        for (const auto& Block : Blocks) {

            if (Block.X == P.X && Block.Y == P.Y) {
                return true;
            }
        }

        return false;
    };

    // 检查蛇身是否位于墙壁上
    for (const auto& P : Snake.Pos) {

        if (IsWall(P.Pnt)) {

            Error("蛇身位于墙壁上");
            return;
        }
    }

    // 检查食物是否位于墙壁上
    if (IsWall(Food)) {

        Error("食物位于墙壁上");
        return;
    }

    // 检查食物是否与蛇身重叠
    for (const auto& P : Snake.Pos) {

        if (P.Pnt.X == Food.X &&
            P.Pnt.Y == Food.Y) {

            Error("食物与蛇身重叠");
            return;
        }
    }

    // 检查可用空地数量
    int EmptyCount = Width * Height -
                     static_cast<int>(Blocks.size());

    if (InitialLength > EmptyCount - 1) {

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
    // 第九步：初始化蛇尾位置
    // ==========================================

    Snake.LastPos = Snake.Pos.back();

}

} // namespace map
} // namespace snake
