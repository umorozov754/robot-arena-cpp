#pragma once

class Game;

class RobotFactory {
 private:
  const int top_left_x_;
  const int top_left_y_;
  int spawn_interval_;
  int move_count_;
  int spawn_rank_;

 public:
  RobotFactory(int x, int y, int spawn_interval, int spawn_rank = 1, int move_count = 0);

  bool UpdateAndTrySpawn(Game& game);

  int GetPositionX() const;
  int GetPositionY() const;
  int GetSpawnInterval() const;
  int GetMoveCount() const;
  int GetSpawnRank() const;
};