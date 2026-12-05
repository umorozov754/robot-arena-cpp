#include "Statuses.h"
#include "Robot.h"
#include "Items.h"
#include <algorithm>

SlowStatus::SlowStatus(int duration) : turns_left_(std::max(1, duration)) {}

void SlowStatus::OnTurnEnd(Robot&) {
  if (turns_left_ > 0) turns_left_--;
}

bool SlowStatus::CanMove() const { return false; }

void SlowStatus::TryStack(const IStatus& other) {
  if (other.GetType() == StatusType::kSlow) {
    const auto* p = static_cast<const SlowStatus*>(&other);
    turns_left_ += p->turns_left_;
  }
}

bool SlowStatus::IsExpired() const { return turns_left_ <= 0; }
std::string SlowStatus::GetName() const { return "Slow"; }
StatusType SlowStatus::GetType() const { return StatusType::kSlow; }
std::string SlowStatus::Serialize() const {
  return "SLOW " + std::to_string(turns_left_) + " 0";
}

OverloadStatus::OverloadStatus() : expired_(false) {}

void OverloadStatus::OnTurnEnd(Robot&) {}
bool OverloadStatus::CanUseAbility() const { return expired_; }
void OverloadStatus::OnAbilityAttempt() { expired_ = true; }

bool OverloadStatus::IsExpired() const { return expired_; }
std::string OverloadStatus::GetName() const { return "Overload"; }
StatusType OverloadStatus::GetType() const { return StatusType::kOverload; }
std::string OverloadStatus::Serialize() const {
  return "OVERLOAD 0 0";
}

BurnStatus::BurnStatus(int duration, int damage_per_turn)
    : turns_left_(std::max(1, duration)), damage_per_turn_(damage_per_turn) {}

void BurnStatus::OnTurnEnd(Robot& target) {
  target.TakeDamage(damage_per_turn_);
  if (turns_left_ > 0) turns_left_--;
}

void BurnStatus::TryStack(const IStatus& other) {
  if (other.GetType() == StatusType::kBurn) {
    const auto* p = static_cast<const BurnStatus*>(&other);
    turns_left_ += p->turns_left_;
  }
}

bool BurnStatus::IsExpired() const { return turns_left_ <= 0; }
std::string BurnStatus::GetName() const { return "Burn"; }
StatusType BurnStatus::GetType() const { return StatusType::kBurn; }
std::string BurnStatus::Serialize() const {
  return "BURN " + std::to_string(turns_left_) + " " + std::to_string(damage_per_turn_);
}

ShieldStatus::ShieldStatus(int shield_points) : shield_points_(std::max(0, shield_points)) {}

void ShieldStatus::OnTurnEnd(Robot&) {}

int ShieldStatus::ModifyIncomingDamage(int damage) {
  if (shield_points_ <= 0) return damage;

  if (damage <= shield_points_) {
    shield_points_ -= damage;
    return 0;
  } else {
    int remaining = damage - shield_points_;
    shield_points_ = 0;
    return remaining;
  }
}

void ShieldStatus::TryStack(const IStatus& other) {
  if (other.GetType() == StatusType::kShield) {
    const auto* p = static_cast<const ShieldStatus*>(&other);
    shield_points_ += p->shield_points_;
  }
}

bool ShieldStatus::IsExpired() const { return shield_points_ <= 0; }
std::string ShieldStatus::GetName() const { return "Shield"; }
StatusType ShieldStatus::GetType() const { return StatusType::kShield; }
int ShieldStatus::GetShieldPoints() const { return shield_points_; }
std::string ShieldStatus::Serialize() const {
  return "SHIELD " + std::to_string(shield_points_) + " 0";
}

AttackBoostStatus::AttackBoostStatus(int duration, int bonus)
    : duration_(duration), bonus_(bonus) {}

void AttackBoostStatus::OnTurnEnd(Robot&) {
  if (duration_ > 0) duration_--;
}

bool AttackBoostStatus::IsExpired() const { return duration_ <= 0; }
StatusType AttackBoostStatus::GetType() const { return StatusType::kAttackBoost; }
std::string AttackBoostStatus::GetName() const { return "Attack Boost"; }
int AttackBoostStatus::GetAttackBonus() const { return bonus_; }
std::string AttackBoostStatus::Serialize() const {
  return "ATTACK_BOOST " + std::to_string(duration_) + " " + std::to_string(bonus_);
}

ItemPickupStatus::ItemPickupStatus(std::unique_ptr<IItem> item)
    : item_(std::move(item)), is_activated_(false) {}

void ItemPickupStatus::OnTurnEnd(Robot& target) {
  if (!is_activated_) {
    if (target.GetTeam() == Team::kPlayer && item_) {
      target.AddItem(std::move(item_));
    }
    is_activated_ = true;
  }
}

bool ItemPickupStatus::IsExpired() const { return is_activated_; }
StatusType ItemPickupStatus::GetType() const { return StatusType::kItemPickup; }
std::string ItemPickupStatus::GetName() const { return "Picking up item..."; }
std::string ItemPickupStatus::Serialize() const {
  std::string item_tag = "HEALTH";
  if (item_) {
    if (item_->GetName().find("Energy") != std::string::npos) item_tag = "ENERGY";
    else if (item_->GetName().find("Attack") != std::string::npos) item_tag = "ATTACK";
  }
  return "ITEM_" + item_tag + " 0 0";
}