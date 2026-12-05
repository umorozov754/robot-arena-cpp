#include "Cell.h"
#include <algorithm>
#include <random>

Cell::Cell(CellType type, int move_cost, int x, int y)
    : type_(type),
      move_cost_(std::max(1, move_cost)),
      is_discovered_(false),
      is_visible_(false),
      position_x_(x),
      position_y_(y) {} 
      
Cell::Cell(int x, int y) : Cell(CellType::kFree, 1, x, y) {}

CellType Cell::GetCellType() const { return type_; }

int Cell::GetMoveCost() const { return move_cost_; }

bool Cell::IsDiscovered() const { return is_discovered_; }

bool Cell::IsVisible() const { return is_visible_; }

bool Cell::IsOccupied() const {
  return !robot_.expired();
}

int Cell::GetPositionX() const { return position_x_; }
int Cell::GetPositionY() const { return position_y_; }

std::shared_ptr<Robot> Cell::GetOccupant() const { 
  return robot_.lock(); 
}

void Cell::SetOccupant(std::weak_ptr<Robot> occupant) {
  robot_ = occupant;
}

void Cell::ClearOccupant() {
  robot_.reset();
}

void Cell::SetCellType(CellType type) {
  type_ = type;
}

void Cell::SetMoveCost(int cost) {
  move_cost_ = std::max(1, cost);
}

void Cell::SetDiscovered(bool discovered) {
  is_discovered_ = discovered;
}

void Cell::SetVisible(bool visible) {
  is_visible_ = visible;
  if (visible) {
    is_discovered_ = true;
  }
}

bool Cell::HasStatuses() const {
  return !statuses_.empty();
}

const std::vector<std::unique_ptr<IStatus>>& Cell::GetStatuses() const { return statuses_; }

void Cell::AddStatus(std::unique_ptr<IStatus> status) {
  if (status) {
    statuses_.push_back(std::move(status));
  }
}

std::unique_ptr<IStatus> Cell::ExtractRandomStatus() {
  if (statuses_.empty()) return nullptr;

  static std::random_device rd;
  static std::mt19937 gen(rd());
  std::uniform_int_distribution<size_t> dist(0, statuses_.size() - 1);

  size_t index = dist(gen);
  auto status = std::move(statuses_[index]);
  statuses_.erase(statuses_.begin() + index);
  return status;
}