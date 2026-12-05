#pragma once
#include <vector>
#include <memory>
#include <string>
#include "IAbility.h"
#include "IStatus.h"
#include "Items.h"

enum class Team { kPlayer, kEnemy, kAlly };

class Robot {
 public:
  Robot(int max_health, int max_energy, int attack, int speed, Team team, int x, int y);
  Robot();

  int GetHealth() const;
  int GetMaxHealth() const;
  int GetEnergy() const;
  int GetMaxEnergy() const;
  int GetAttack() const;
  int GetCurrentExperience() const;
  int GetExperienceToRankUp() const;
  int GetRank() const;
  int GetSpeed() const;
  Team GetTeam() const;
  int GetPositionX() const;
  int GetPositionY() const;
  int GetMovePoints() const;

  void SetPosition(int x, int y);
  void SetInitialRank(int target_rank);
  void PrepareForNextLevel(bool clear_statuses = true);
  void RestoreStats(int max_health, int health, int max_energy, int energy,
                    int attack, int speed, int rank, int current_exp,
                    int exp_to_rank_up, int pending_rank_ups, int move_points);

  bool Heal(int health_points);
  bool TakeDamage(int damage_points);
  bool RestoreEnergy(int energy_points);
  bool ConsumeEnergy(int energy_points);
  bool AddExperience(int experience_points);
  bool IsEnemyWith(const Robot& other) const;

  void ResetMovePoints();
  bool UseMovePoints(int points);
  bool Interact(Robot& target);

  void AddAbility(std::unique_ptr<IAbility> ability);
  const std::vector<std::unique_ptr<IAbility>>& GetAbilities() const;
  bool UseAbility(size_t index, int target_x = 0, int target_y = 0);
  bool HasAbility(const std::string& name) const;
  bool UpgradeAbility(size_t index);

  int GetPendingRankUps() const;
  void ConsumeRankUp();

  void AddStatus(std::unique_ptr<IStatus> status);
  const std::vector<std::unique_ptr<IStatus>>& GetStatuses() const;
  void ProcessTurnEnd();
  bool CanMove() const;
  int GetTotalShield() const;

  void AddItem(std::unique_ptr<IItem> item);
  void UseItem(size_t index);
  const std::vector<std::unique_ptr<IItem>>& GetInventory() const;
  int GetTotalAttack() const;

 private:
  void CheckRankUp();
  void RemoveExpiredStatuses();

  int max_health_;
  int health_;
  int max_energy_;
  int energy_;
  int attack_;
  int speed_;
  Team team_;
  int current_experience_;
  int experience_to_rank_up_;
  int rank_;
  int position_x_;
  int position_y_;
  int move_points_;

  int pending_rank_ups_;
  std::vector<std::unique_ptr<IAbility>> abilities_;
  std::vector<std::unique_ptr<IStatus>> statuses_;
  std::vector<std::unique_ptr<IItem>> inventory_;
};