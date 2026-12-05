#include "Robot.h"
#include "Statuses.h"
#include <algorithm>

Robot::Robot(int max_health, int max_energy, int attack, int speed, Team team,
             int x, int y)
    : max_health_(std::max(1, max_health)),
      health_(max_health_),
      max_energy_(std::max(1, max_energy)),
      energy_(max_energy_),
      attack_(std::max(1, attack)),
      speed_(std::max(1, speed)),
      team_(team),
      current_experience_(0),
      experience_to_rank_up_(10),
      rank_(1),
      position_x_(x),
      position_y_(y),
      move_points_(speed),
      pending_rank_ups_(0) {}

Robot::Robot() : Robot(100, 100, 1, 1, Team::kAlly, 0, 0) {}

int Robot::GetHealth() const { return health_; }
int Robot::GetMaxHealth() const { return max_health_; }
int Robot::GetEnergy() const { return energy_; }
int Robot::GetMaxEnergy() const { return max_energy_; }
int Robot::GetAttack() const { return attack_; }
int Robot::GetCurrentExperience() const { return current_experience_; }
int Robot::GetExperienceToRankUp() const { return experience_to_rank_up_; }
int Robot::GetRank() const { return rank_; }
int Robot::GetSpeed() const { return speed_; }
Team Robot::GetTeam() const { return team_; }
int Robot::GetPositionX() const { return position_x_; }
int Robot::GetPositionY() const { return position_y_; }

void Robot::SetPosition(int x, int y) {
  position_x_ = x;
  position_y_ = y;
}

void Robot::SetInitialRank(int target_rank) {
  while (rank_ < target_rank) {
    ++rank_;
    max_health_ += 10;
    health_ = max_health_;
    max_energy_ += 10;
    energy_ = max_energy_;
    attack_ += 1;
    experience_to_rank_up_ += 10;
  }
}

void Robot::PrepareForNextLevel(bool clear_statuses) {
  energy_ = max_energy_;
  if (clear_statuses) {
    statuses_.clear();
  }
  ResetMovePoints();
}

void Robot::RestoreStats(int max_health, int health, int max_energy, int energy,
                         int attack, int speed, int rank, int current_exp,
                         int exp_to_rank_up, int pending_rank_ups, int move_points) {
  max_health_ = max_health;
  health_ = health;
  max_energy_ = max_energy;
  energy_ = energy;
  attack_ = attack;
  speed_ = speed;
  rank_ = rank;
  current_experience_ = current_exp;
  experience_to_rank_up_ = exp_to_rank_up;
  pending_rank_ups_ = pending_rank_ups;
  move_points_ = move_points;
}

bool Robot::Heal(int health_points) {
  if (health_points <= 0) return false;
  health_ = std::min(health_ + health_points, max_health_);
  return true;
}

bool Robot::TakeDamage(int damage_points) {
  int modified_damage = damage_points;
  for (auto& status : statuses_) {
    modified_damage = status->ModifyIncomingDamage(modified_damage);
  }

  health_ -= modified_damage;
  if (health_ < 0) health_ = 0;

  return health_ > 0;
}

bool Robot::RestoreEnergy(int energy_points) {
  if (energy_points <= 0) return false;
  energy_ = std::min(energy_ + energy_points, max_energy_);
  return true;
}

bool Robot::ConsumeEnergy(int energy_points) {
  if (energy_points <= 0) return false;
  energy_ = std::max(energy_ - energy_points, 0);
  return true;
}

bool Robot::AddExperience(int experience_points) {
  if (experience_points <= 0) return false;
  current_experience_ += experience_points;
  CheckRankUp();
  return true;
}

bool Robot::IsEnemyWith(const Robot& other) const {
  if ((team_ == Team::kPlayer || team_ == Team::kAlly) && other.GetTeam() == Team::kEnemy) {
    return true;
  }
  if (team_ == Team::kEnemy && (other.GetTeam() == Team::kPlayer || other.GetTeam() == Team::kAlly)) {
    return true;
  }
  return false;
}

void Robot::CheckRankUp() {
  while (current_experience_ >= experience_to_rank_up_) {
    ++rank_;
    ++pending_rank_ups_;

    max_health_ += 10;
    health_ = max_health_;
    max_energy_ += 10;
    RestoreEnergy(10);
    attack_ += 1;

    experience_to_rank_up_ += 10;
  }
}

int Robot::GetPendingRankUps() const { return pending_rank_ups_; }

void Robot::ConsumeRankUp() {
  if (pending_rank_ups_ > 0) {
    --pending_rank_ups_;
  }
}

bool Robot::HasAbility(const std::string& name) const {
  for (const auto& ability : abilities_) {
    if (ability && ability->GetName() == name) {
      return true;
    }
  }
  return false;
}

bool Robot::UpgradeAbility(size_t index) {
  if (index >= abilities_.size() || !abilities_[index]) {
    return false;
  }
  abilities_[index]->Upgrade();
  return true;
}

int Robot::GetMovePoints() const { return move_points_; }

void Robot::ResetMovePoints() { move_points_ = speed_; }

bool Robot::UseMovePoints(int points) {
  if (points <= 0 || move_points_ < points) return false;
  move_points_ -= points;
  return true;
}

bool Robot::Interact(Robot& target) {
  if (this == &target) return false;

  if (IsEnemyWith(target)) {
    target.TakeDamage(this->GetTotalAttack());
    this->UseMovePoints(this->GetMovePoints());

    if (target.GetHealth() <= 0) {
      AddExperience(5);
      energy_ = max_energy_;
      this->ResetMovePoints();
    }
  } else {
    target.Heal(attack_);
    this->UseMovePoints(this->GetMovePoints());
  }
  return true;
}

void Robot::AddAbility(std::unique_ptr<IAbility> ability) {
  if (ability) {
    abilities_.push_back(std::move(ability));
  }
}

const std::vector<std::unique_ptr<IAbility>>& Robot::GetAbilities() const { return abilities_; }

bool Robot::UseAbility(size_t index, int target_x, int target_y) {
  if (index >= abilities_.size() || !abilities_[index]) return false;

  for (auto& status : statuses_) {
    if (!status->CanUseAbility()) {
      status->OnAbilityAttempt();
      RemoveExpiredStatuses();
      return false;
    }
  }

  abilities_[index]->SetTarget(target_x, target_y);

  if (!abilities_[index]->CanExecute()) {
    return false;
  }

  return abilities_[index]->Execute();
}

bool Robot::CanMove() const {
  for (const auto& status : statuses_) {
    if (!status->CanMove()) {
      return false;
    }
  }
  return true;
}

void Robot::AddStatus(std::unique_ptr<IStatus> status) {
  if (!status) return;

  for (auto& s : statuses_) {
    if (s->GetType() == status->GetType()) {
      s->TryStack(*status);
      return;
    }
  }

  statuses_.push_back(std::move(status));
}

const std::vector<std::unique_ptr<IStatus>>& Robot::GetStatuses() const {
  return statuses_;
}

void Robot::ProcessTurnEnd() {
  for (auto& status : statuses_) {
    status->OnTurnEnd(*this);
  }
  RemoveExpiredStatuses();
}

void Robot::RemoveExpiredStatuses() {
  for (auto it = statuses_.begin(); it != statuses_.end(); ) {
    if ((*it)->IsExpired()) {
      it = statuses_.erase(it);
    } else {
      ++it;
    }
  }
}

int Robot::GetTotalShield() const {
  int total_shield = 0;
  for (const auto& status : statuses_) {
    if (status->GetType() == StatusType::kShield) {
      const auto* shield = static_cast<const ShieldStatus*>(status.get());
      total_shield += shield->GetShieldPoints();
    }
  }
  return total_shield;
}

void Robot::AddItem(std::unique_ptr<IItem> item) {
  if (item) inventory_.push_back(std::move(item));
}

void Robot::UseItem(size_t index) {
  if (index < inventory_.size()) {
    inventory_[index]->Use(*this);
    inventory_.erase(inventory_.begin() + index);
  }
}

const std::vector<std::unique_ptr<IItem>>& Robot::GetInventory() const {
  return inventory_;
}

int Robot::GetTotalAttack() const {
  int total = attack_;
  for (const auto& status : statuses_) {
    total += status->GetAttackBonus();
  }
  return total;
}