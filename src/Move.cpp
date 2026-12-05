#include "Move.h"
#include "Cell.h"
#include <algorithm>

bool Move::TryToMove(Robot& robot, Direction direction, Map& map, std::string* out_message) {
  constexpr int kMoveEnergyCost = 6;

  if (robot.GetEnergy() < kMoveEnergyCost) {
    return false;
  }

  int robot_x = robot.GetPositionX();
  int robot_y = robot.GetPositionY();

  switch (direction) {
    case Direction::kUp: robot_y--; break;
    case Direction::kDown: robot_y++; break;
    case Direction::kRight: robot_x++; break;
    case Direction::kLeft: robot_x--; break;
  }

  if (!map.IsValidPosition(robot_x, robot_y)) return false;

  Cell* current_cell = map.GetCell(robot.GetPositionX(), robot.GetPositionY());
  Cell* next_cell = map.GetCell(robot_x, robot_y);

  if (next_cell->GetCellType() == CellType::kWall || next_cell->GetCellType() == CellType::kFactory) return false;

  if (next_cell->IsOccupied()) {
    std::shared_ptr<Robot> another_robot = next_cell->GetOccupant();
    if (!another_robot) return false;

    if (robot.GetMovePoints() < 1) return false;

    robot.ConsumeEnergy(kMoveEnergyCost);
    robot.Interact(*another_robot);

    if (another_robot->GetHealth() <= 0) {
      auto robot_ptr = current_cell->GetOccupant();
      current_cell->ClearOccupant();
      next_cell->SetOccupant(robot_ptr);
      robot.SetPosition(robot_x, robot_y);

      if (next_cell->HasStatuses()) {
        auto status = next_cell->ExtractRandomStatus();
        if (status) {
          std::string status_name = status->GetName();
          robot.AddStatus(std::move(status));
          if (out_message) {
            *out_message = "Stepped on a status cell and received: " + status_name;
          }
        }
      }

      return true;
    }
    
    return true; 
  }

  int cost = next_cell->GetMoveCost();
  if (robot.GetMovePoints() < cost) return false;

  robot.UseMovePoints(cost);
  robot.ConsumeEnergy(kMoveEnergyCost);
  
  auto robot_ptr = current_cell->GetOccupant();
  current_cell->ClearOccupant();
  next_cell->SetOccupant(robot_ptr);
  robot.SetPosition(robot_x, robot_y);

  if (next_cell->HasStatuses()) {
    auto status = next_cell->ExtractRandomStatus();
    if (status) {
      std::string status_name = status->GetName();
      robot.AddStatus(std::move(status));
      if (out_message) {
        *out_message = "Stepped on a status cell and received: " + status_name;
      }
    }
  }

  return true;
}