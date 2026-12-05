#include "Items.h"
#include "Robot.h"
#include "Statuses.h"

std::string HealthItem::GetName() const { return "Health Potion (+25 HP)"; }
void HealthItem::Use(Robot& target) {
  target.Heal(25);
}

std::string EnergyItem::GetName() const { return "Energy Battery (+20 E)"; }
void EnergyItem::Use(Robot& target) {
  target.RestoreEnergy(20);
}

std::string AttackItem::GetName() const { return "Attack Stimpack (+10 Dmg / 3 turns)"; }
void AttackItem::Use(Robot& target) {
  target.AddStatus(std::make_unique<AttackBoostStatus>(3, 10));
}