#pragma once
#include <string>

class Robot; 

class IItem {
 public:
  virtual ~IItem() = default;
  virtual std::string GetName() const = 0;
  virtual void Use(Robot& target) = 0;
};

class HealthItem : public IItem {
 public:
  std::string GetName() const override;
  void Use(Robot& target) override;
};

class EnergyItem : public IItem {
 public:
  std::string GetName() const override;
  void Use(Robot& target) override;
};

class AttackItem : public IItem {
 public:
  std::string GetName() const override;
  void Use(Robot& target) override;
};