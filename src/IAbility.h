#pragma once
#include <string>

class IAbility {
 public:
  virtual ~IAbility() = default;

  virtual bool CanExecute() const = 0;
  virtual bool Execute() = 0;

  virtual void SetTarget(int, int) {}
  virtual int GetEnergyCost() const = 0;
  virtual std::string GetName() const = 0;
  virtual void Upgrade() = 0;
  virtual bool RequiresTarget() const = 0;
  virtual int GetLevel() const = 0;
};