#pragma once

#include <vector>
#include <memory>
#include "IStatus.h"

class Robot;

enum class CellType {
  kWall,
  kFree,
  kFactory
};

class Cell {
 private:
  CellType type_;
  int move_cost_;        
  bool is_discovered_; 
  bool is_visible_;
  std::weak_ptr<Robot> robot_;
  const int position_x_;
  const int position_y_;   

  std::vector<std::unique_ptr<IStatus>> statuses_;
 public:
  Cell(CellType type, int move_cost, int x, int y);
  Cell(int x, int y);

  CellType GetCellType() const;
  int GetMoveCost() const;
  bool IsDiscovered() const;
  bool IsVisible() const;
  bool IsOccupied() const;
  int GetPositionX() const;
  int GetPositionY() const;

  std::shared_ptr<Robot> GetOccupant() const;
  void SetOccupant(std::weak_ptr<Robot> occupant);
  void ClearOccupant();

  void SetCellType(CellType type);
  void SetMoveCost(int cost);
  void SetDiscovered(bool discovered);
  void SetVisible(bool visible);

  bool HasStatuses() const;
  const std::vector<std::unique_ptr<IStatus>>& GetStatuses() const;
  void AddStatus(std::unique_ptr<IStatus> status);
  std::unique_ptr<IStatus> ExtractRandomStatus();

};
