#include "Abilities.h"
#include "Robot.h"
#include "Map.h"
#include "Cell.h"
#include "Statuses.h"
#include <cmath>
#include <algorithm>

AoEAttackAbility::AoEAttackAbility(Robot& caster, Map& map)
    : caster_(caster), map_(map), energy_cost_(15), radius_(1), level_(1) {}

bool AoEAttackAbility::CanExecute() const {
  return caster_.GetEnergy() >= energy_cost_;
}

bool AoEAttackAbility::Execute() {
  if (!CanExecute()) return false;

  caster_.ConsumeEnergy(energy_cost_);
  int cx = caster_.GetPositionX();
  int cy = caster_.GetPositionY();

  for (int dy = -radius_; dy <= radius_; ++dy) {
    for (int dx = -radius_; dx <= radius_; ++dx) {
      if (dx == 0 && dy == 0) continue;
      int tx = cx + dx;
      int ty = cy + dy;

      const Cell* cell = map_.GetCell(tx, ty);
      if (cell && cell->IsOccupied()) {
        auto target = cell->GetOccupant();
        if (target && caster_.IsEnemyWith(*target)) {
          target->TakeDamage(caster_.GetTotalAttack());
          target->AddStatus(std::make_unique<OverloadStatus>());
          if (target->GetHealth() <= 0) {
            caster_.AddExperience(5);
          }
        }
      }
    }
  }
  return true;
}

int AoEAttackAbility::GetEnergyCost() const { return energy_cost_; }
std::string AoEAttackAbility::GetName() const { return "AoE Attack"; }
void AoEAttackAbility::Upgrade() {
  ++level_;
  radius_ += 1;
  energy_cost_ = std::max(5, energy_cost_ - 2);
}
bool AoEAttackAbility::RequiresTarget() const { return false; }
int AoEAttackAbility::GetLevel() const { return level_; }

RangedAttackAbility::RangedAttackAbility(Robot& caster, Map& map)
    : caster_(caster), map_(map), target_x_(0), target_y_(0),
      energy_cost_(12), range_(3), bonus_damage_(5), level_(1) {}

void RangedAttackAbility::SetTarget(int x, int y) {
  target_x_ = x;
  target_y_ = y;
}

bool RangedAttackAbility::CanExecute() const {
  if (caster_.GetEnergy() < energy_cost_) return false;
  if (target_x_ == 0 && target_y_ == 0) return false;
  if (std::abs(target_x_) > range_ || std::abs(target_y_) > range_) return false;

  int abs_x = caster_.GetPositionX() + target_x_;
  int abs_y = caster_.GetPositionY() + target_y_;

  const Cell* cell = map_.GetCell(abs_x, abs_y);
  if (!cell || !cell->IsVisible() || !cell->IsOccupied()) return false;

  return caster_.IsEnemyWith(*cell->GetOccupant());
}

bool RangedAttackAbility::Execute() {
  if (!CanExecute()) return false;

  caster_.ConsumeEnergy(energy_cost_);
  int abs_x = caster_.GetPositionX() + target_x_;
  int abs_y = caster_.GetPositionY() + target_y_;

  const Cell* cell = map_.GetCell(abs_x, abs_y);
  auto target = cell->GetOccupant();
  if (!target) return false;

  target->TakeDamage(caster_.GetTotalAttack() + bonus_damage_);
  target->AddStatus(std::make_unique<BurnStatus>(3, 5));

  if (target->GetHealth() <= 0) {
    caster_.AddExperience(5);
  }
  return true;
}

int RangedAttackAbility::GetEnergyCost() const { return energy_cost_; }
std::string RangedAttackAbility::GetName() const { return "Ranged Attack"; }
void RangedAttackAbility::Upgrade() {
  ++level_;
  bonus_damage_ += 5;
  range_ += 1;
}
bool RangedAttackAbility::RequiresTarget() const { return true; }
int RangedAttackAbility::GetLevel() const { return level_; }

HealAbility::HealAbility(Robot& caster)
    : caster_(caster), energy_cost_(15), heal_amount_(20), level_(1) {}

bool HealAbility::CanExecute() const {
  return caster_.GetEnergy() >= energy_cost_;
}

bool HealAbility::Execute() {
  if (!CanExecute()) return false;

  caster_.ConsumeEnergy(energy_cost_);
  int missing_hp = caster_.GetMaxHealth() - caster_.GetHealth();
  int overheal = heal_amount_ - missing_hp;

  caster_.Heal(heal_amount_);
  if (overheal > 0) {
    caster_.AddStatus(std::make_unique<ShieldStatus>(overheal));
  }
  return true;
}

int HealAbility::GetEnergyCost() const { return energy_cost_; }
std::string HealAbility::GetName() const { return "Heal"; }
void HealAbility::Upgrade() {
  ++level_;
  heal_amount_ += 10;
}
bool HealAbility::RequiresTarget() const { return false; }
int HealAbility::GetLevel() const { return level_; }

TeleportAbility::TeleportAbility(Robot& caster, Map& map)
    : caster_(caster), map_(map), target_x_(0), target_y_(0),
      energy_cost_(10), range_(5), level_(1) {}

void TeleportAbility::SetTarget(int x, int y) {
  target_x_ = x;
  target_y_ = y;
}

bool TeleportAbility::CanExecute() const {
  if (caster_.GetEnergy() < energy_cost_) return false;
  if (target_x_ == 0 && target_y_ == 0) return false;
  if (std::abs(target_x_) > range_ || std::abs(target_y_) > range_) return false;

  int abs_x = caster_.GetPositionX() + target_x_;
  int abs_y = caster_.GetPositionY() + target_y_;

  const Cell* cell = map_.GetCell(abs_x, abs_y);
  if (!cell || !cell->IsVisible()) return false;

  return map_.IsCellWalkable(abs_x, abs_y);
}

bool TeleportAbility::Execute() {
  if (!CanExecute()) return false;

  caster_.ConsumeEnergy(energy_cost_);
  int old_x = caster_.GetPositionX();
  int old_y = caster_.GetPositionY();
  int new_x = old_x + target_x_;
  int new_y = old_y + target_y_;

  Cell* old_cell = map_.GetCell(old_x, old_y);
  Cell* new_cell = map_.GetCell(new_x, new_y);

  if (old_cell && new_cell) {
    auto caster_ptr = old_cell->GetOccupant();
    old_cell->ClearOccupant();
    new_cell->SetOccupant(caster_ptr);
  }
  caster_.SetPosition(new_x, new_y);

  return true;
}

int TeleportAbility::GetEnergyCost() const { return energy_cost_; }
std::string TeleportAbility::GetName() const { return "Teleport"; }
void TeleportAbility::Upgrade() {
  ++level_;
  range_ += 1;
}
bool TeleportAbility::RequiresTarget() const { return true; }
int TeleportAbility::GetLevel() const { return level_; }