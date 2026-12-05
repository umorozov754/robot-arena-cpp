#pragma once

#include <vector>
#include "Cell.h"

class Map {
 private:
  int width_;
  int height_;
  std::vector<std::vector<Cell>> grid_;

  void InitMap();

 public:
  static constexpr int kMinSize = 5;
  static constexpr int kMaxSize = 50;

  Map(int width, int height);

  void ResetRandom(int width, int height, int status_density_bonus = 0);
  void ResetEmpty(int width, int height);

  int GetWidth() const;
  int GetHeight() const;

  bool IsValidPosition(int x, int y) const;

  Cell* GetCell(int x, int y);
  const Cell* GetCell(int x, int y) const;

  bool IsCellWalkable(int x, int y) const;

  void UpdateVisibility(int center_x, int center_y, int vision_radius);

  std::unique_ptr<IStatus> CreateRandomCellStatus();
  void GenerateCellStatuses(int status_density_bonus = 0);
};