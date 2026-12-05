#pragma once
#include "IStatus.h"
#include <memory>

class IItem;

class SlowStatus : public IStatus {
 public:
  SlowStatus(int duration);

  void OnTurnEnd(Robot& target) override;
  bool CanMove() const override;
  void TryStack(const IStatus& other) override;
  bool IsExpired() const override;
  std::string GetName() const override;
  StatusType GetType() const override;
  std::string Serialize() const override;

 private:
  int turns_left_;
};

class OverloadStatus : public IStatus {
 public:
  OverloadStatus();

  void OnTurnEnd(Robot& target) override;
  bool CanUseAbility() const override;
  void OnAbilityAttempt() override;
  bool IsExpired() const override;
  std::string GetName() const override;
  StatusType GetType() const override;
  std::string Serialize() const override;

 private:
  bool expired_;
};

class BurnStatus : public IStatus {
 public:
  BurnStatus(int duration, int damage_per_turn);

  void OnTurnEnd(Robot& target) override;
  void TryStack(const IStatus& other) override;
  bool IsExpired() const override;
  std::string GetName() const override;
  StatusType GetType() const override;
  std::string Serialize() const override;

 private:
  int turns_left_;
  int damage_per_turn_;
};

class ShieldStatus : public IStatus {
 public:
  ShieldStatus(int shield_points);
  int GetShieldPoints() const;

  void OnTurnEnd(Robot& target) override;
  int ModifyIncomingDamage(int damage) override;
  void TryStack(const IStatus& other) override;
  bool IsExpired() const override;
  std::string GetName() const override;
  StatusType GetType() const override;
  std::string Serialize() const override;

 private:
  int shield_points_;
};

class AttackBoostStatus : public IStatus {
 public:
  AttackBoostStatus(int duration, int bonus);

  void OnTurnEnd(Robot& target) override;
  bool IsExpired() const override;
  StatusType GetType() const override;
  std::string GetName() const override;
  int GetAttackBonus() const override;
  std::string Serialize() const override;

 private:
  int duration_;
  int bonus_;
};

class ItemPickupStatus : public IStatus {
 public:
  ItemPickupStatus(std::unique_ptr<IItem> item);

  void OnTurnEnd(Robot& target) override;
  bool IsExpired() const override;
  StatusType GetType() const override;
  std::string GetName() const override;
  std::string Serialize() const override;

 private:
  std::unique_ptr<IItem> item_;
  bool is_activated_;
};