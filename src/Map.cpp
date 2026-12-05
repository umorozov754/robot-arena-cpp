#include "Map.h"
#include "Items.h"
#include "Statuses.h"

#include <algorithm>
#include <random>

Map::Map(int width, int height)
    : width_(std::clamp(width, kMinSize, kMaxSize)),
      height_(std::clamp(height, kMinSize, kMaxSize)) {
  InitMap();
}

void Map::ResetRandom(int width, int height, int status_density_bonus) {
  width_ = std::clamp(width, kMinSize, kMaxSize);
  height_ = std::clamp(height, kMinSize, kMaxSize);
  grid_.clear();
  InitMap();
  GenerateCellStatuses(status_density_bonus);
}

void Map::ResetEmpty(int width, int height) {
  width_ = std::clamp(width, kMinSize, kMaxSize);
  height_ = std::clamp(height, kMinSize, kMaxSize);
  grid_.clear();
  grid_.resize(height_);
  for (int y = 0; y < height_; ++y) {
    grid_[y].reserve(width_);
    for (int x = 0; x < width_; ++x) {
      grid_[y].emplace_back(CellType::kFree, 1, x, y);
    }
  }
}

int Map::GetWidth() const { return width_; }
int Map::GetHeight() const { return height_; }

bool Map::IsValidPosition(int x, int y) const {
  return x >= 0 && x < width_ && y >= 0 && y < height_;
}

Cell* Map::GetCell(int x, int y) {
  if (!IsValidPosition(x, y)) return nullptr;
  return &grid_[y][x];
}

const Cell* Map::GetCell(int x, int y) const {
  if (!IsValidPosition(x, y)) return nullptr;
  return &grid_[y][x];
}

bool Map::IsCellWalkable(int x, int y) const {
  if (!IsValidPosition(x, y)) return false;
  const Cell& cell = grid_[y][x];
  return cell.GetCellType() != CellType::kWall && cell.GetCellType() != CellType::kFactory && !cell.IsOccupied();
}

void Map::InitMap() {
  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(1, 100);

  grid_.resize(height_);
  for (int y = 0; y < height_; ++y) {
    grid_[y].reserve(width_);
    for (int x = 0; x < width_; ++x) {
      if (x <= 1 && y <= 1) {
        grid_[y].emplace_back(CellType::kFree, 1, x, y);
        continue;
      }

      int random_number = dist(gen);
      if (random_number > 85) {
        grid_[y].emplace_back(CellType::kWall, 1, x, y);
      } else if (random_number > 65) {
        grid_[y].emplace_back(CellType::kFree, 2, x, y);
      } else {
        grid_[y].emplace_back(CellType::kFree, 1, x, y);
      }
    }
  }
}

void Map::UpdateVisibility(int center_x, int center_y, int vision_radius) {
  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      grid_[y][x].SetVisible(false);
    }
  }

  for (int dy = -vision_radius; dy <= vision_radius; ++dy) {
    for (int dx = -vision_radius; dx <= vision_radius; ++dx) {
      int new_x = center_x + dx;
      int new_y = center_y + dy;
      if (IsValidPosition(new_x, new_y)) {
        grid_[new_y][new_x].SetVisible(true);
      }
    }
  }
}

std::unique_ptr<IStatus> Map::CreateRandomCellStatus() {
  static std::random_device rd;
  static std::mt19937 gen(rd());
  std::uniform_int_distribution<int> type_dist(0, 3);

  switch (type_dist(gen)) {
    case 0: return std::make_unique<SlowStatus>(2);
    case 1: return std::make_unique<BurnStatus>(3, 5);
    case 2: return std::make_unique<ShieldStatus>(15);
    case 3: return std::make_unique<OverloadStatus>();
  }
  return nullptr;
}

void Map::GenerateCellStatuses(int status_density_bonus) {
  std::random_device rd;
  std::mt19937 gen(rd());

  int bonus = std::clamp(status_density_bonus, 0, 50);
  double w0 = std::max(10, 60 - bonus);
  double w1 = 30.0 + bonus / 2.0;
  double w2 = 10.0 + (bonus - bonus / 2.0);

  std::discrete_distribution<> count_dist({w0, w1, w2});
  std::uniform_int_distribution<int> item_chance_dist(0, 99);
  std::uniform_int_distribution<int> item_type_dist(0, 2);

  for (int y = 0; y < height_; ++y) {
    for (int x = 0; x < width_; ++x) {
      Cell* cell = GetCell(x, y);
      if (cell && cell->GetCellType() == CellType::kFree) {
        int status_count = count_dist(gen);

        int r = item_chance_dist(gen);
        if (r < 10) {
          int item_r = item_type_dist(gen);
          std::unique_ptr<IItem> item;
          if (item_r == 0) item = std::make_unique<HealthItem>();
          else if (item_r == 1) item = std::make_unique<EnergyItem>();
          else item = std::make_unique<AttackItem>();

          cell->AddStatus(std::make_unique<ItemPickupStatus>(std::move(item)));
        }

        for (int i = 0; i < status_count; ++i) {
          auto status = CreateRandomCellStatus();
          if (status) {
            bool exists = false;
            for (const auto& existing : cell->GetStatuses()) {
              if (existing->GetType() == status->GetType()) {
                exists = true;
                break;
              }
            }
            if (!exists) {
              cell->AddStatus(std::move(status));
            }
          }
        }
      }
    }
  }
}