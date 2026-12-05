#pragma once

#include "Map.h"
#include "Robot.h"

enum class Direction {
  kUp,
  kDown,
  kLeft,
  kRight
};

class Move {
 public:
  static bool TryToMove(Robot& robot, Direction direction, Map& map, std::string* out_message = nullptr);
};
