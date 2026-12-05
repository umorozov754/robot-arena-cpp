#pragma once
#include "IAbility.h"

class Robot;
class Map;

class AoEAttackAbility : public IAbility {
 public:
  AoEAttackAbility(Robot& caster, Map& map);

  bool CanExecute() const override;
  bool Execute() override;

  int GetEnergyCost() const override;
  std::string GetName() const override;
  void Upgrade() override;
  bool RequiresTarget() const override;
  int GetLevel() const override;

 private:
  Robot& caster_;
  Map& map_;
  int energy_cost_;
  int radius_;
  int level_;
};

class RangedAttackAbility : public IAbility {
 public:
  RangedAttackAbility(Robot& caster, Map& map);

  void SetTarget(int x, int y) override;
  bool CanExecute() const override;
  bool Execute() override;

  int GetEnergyCost() const override;
  std::string GetName() const override;
  void Upgrade() override;
  bool RequiresTarget() const override;
  int GetLevel() const override;

 private:
  Robot& caster_;
  Map& map_;
  int target_x_;
  int target_y_;
  int energy_cost_;
  int range_;
  int bonus_damage_;
  int level_;
};

class HealAbility : public IAbility {
 public:
  explicit HealAbility(Robot& caster);

  bool CanExecute() const override;
  bool Execute() override;

  int GetEnergyCost() const override;
  std::string GetName() const override;
  void Upgrade() override;
  bool RequiresTarget() const override;
  int GetLevel() const override;

 private:
  Robot& caster_;
  int energy_cost_;
  int heal_amount_;
  int level_;
};

class TeleportAbility : public IAbility {
 public:
  TeleportAbility(Robot& caster, Map& map);

  void SetTarget(int x, int y) override;
  bool CanExecute() const override;
  bool Execute() override;

  int GetEnergyCost() const override;
  std::string GetName() const override;
  void Upgrade() override;
  bool RequiresTarget() const override;
  int GetLevel() const override;

 private:
  Robot& caster_;
  Map& map_;
  int target_x_;
  int target_y_;
  int energy_cost_;
  int range_;
  int level_;
};