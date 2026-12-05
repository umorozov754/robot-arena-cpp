#pragma once
#include <string>

class Robot;

enum class StatusType {
  kSlow,
  kOverload,
  kBurn,
  kShield,
  kAttackBoost,
  kItemPickup
};

class IStatus {
 public:
  virtual ~IStatus() = default;

  virtual void OnTurnEnd(Robot& target) = 0;
  virtual bool IsExpired() const = 0;
  virtual std::string GetName() const = 0;
  virtual StatusType GetType() const = 0;
  virtual std::string Serialize() const = 0;

  virtual bool CanMove() const { return true; }
  virtual bool CanUseAbility() const { return true; }
  virtual void OnAbilityAttempt() {}
  virtual int ModifyIncomingDamage(int damage) { return damage; }
  virtual void TryStack(const IStatus&) {}
  virtual int GetAttackBonus() const { return 0; }
};