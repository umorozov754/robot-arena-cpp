#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <vector>

enum class GameDifficulty {
  kEasy = 0,
  kNormal = 1,
  kHard = 2
};

enum class GameModifier {
  kOneAbilityPerTurn = 0,
  kRandomStatusEachTurn = 1,
  kKeepStatusesBetweenLevels = 2,
  kNoAbilityUpgrades = 3
};

inline std::string DifficultyToString(GameDifficulty diff) {
  switch (diff) {
    case GameDifficulty::kEasy: return "Easy";
    case GameDifficulty::kNormal: return "Normal";
    case GameDifficulty::kHard: return "Hard";
  }
  return "Normal";
}

inline std::string ModifierToString(GameModifier mod) {
  switch (mod) {
    case GameModifier::kOneAbilityPerTurn:
      return "Only 1 ability per turn";
    case GameModifier::kRandomStatusEachTurn:
      return "Random status applied every turn";
    case GameModifier::kKeepStatusesBetweenLevels:
      return "Statuses persist between levels";
    case GameModifier::kNoAbilityUpgrades:
      return "Cannot upgrade abilities on rank up";
  }
  return "Unknown";
}

inline std::vector<GameModifier> RollRandomModifiers(GameDifficulty diff) {
  int count = 0;
  if (diff == GameDifficulty::kNormal) count = 1;
  else if (diff == GameDifficulty::kHard) count = 2;

  if (count == 0) return {};

  std::vector<GameModifier> pool = {
      GameModifier::kOneAbilityPerTurn,
      GameModifier::kRandomStatusEachTurn,
      GameModifier::kKeepStatusesBetweenLevels,
      GameModifier::kNoAbilityUpgrades
  };

  std::random_device rd;
  std::mt19937 gen(rd());
  std::shuffle(pool.begin(), pool.end(), gen);

  pool.resize(static_cast<size_t>(count));
  return pool;
}