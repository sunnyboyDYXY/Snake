#pragma once

#include "map.h"

namespace snake {

namespace game {

// Quit 仅由界面层使用：玩家按 Q 主动结束本局返回菜单。
enum Status {
  Valid,
  Invalid,
  Success,
  Quit,
};

/*
 * 整体判定顺序：
 *   根据当前方向及合法转向请求，计算相邻目标格；
 *   检查边界与墙壁；
 *   检查自身碰撞（普通移动允许进入本步会腾空的旧尾格）；
 *   处理食物、增长、胜利及新食物生成。
 */
class Game {
public:
  Game(const std::string &FileName, error::ErrorListener &Listener);

  Status advance(map::Direction Request);
  Status getStatus() const { return CurrentStatus; }

  int getScore() const { return Score; }
  int getEaten() const { return Score / 10; }
  int getStep() const { return Step; }

  map::GameMap &getMap() { return Map; }
  const map::GameMap &getMap() const { return Map; }
  error::ErrorListener &getListener() { return Listener; }

  void refresh() {
    // 重开一局：上一局的结束原因已经消费过，地图错误重新收集。
    Listener.clear();
    Map.refresh();
    Score = 0;
    Step = 0;
    CurrentStatus = Listener.checkFatalError() ? Invalid : Valid;
  }

private:
  error::ErrorListener &Listener;
  map::GameMap Map;
  int Score = 0;
  int Step = 0;
  Status CurrentStatus = Valid;

  Status update();
  map::Point getNextHead();
};

} // namespace game

} // namespace snake
