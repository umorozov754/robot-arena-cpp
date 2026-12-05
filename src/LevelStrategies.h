#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Game.h"

enum class StrategyKind {
  kFixed,
  kRandom,
  kEndless
};

struct FixedEnemySpec {
  int x;
  int y;
  int rank;
};

struct FixedFactorySpec {
  int x;
  int y;
  int interval;
  int rank;
};

struct FixedStatusSpec {
  int x;
  int y;
  std::string type;
  int param1;
  int param2;
};

struct FixedLevelData {
  int width = 12;
  int height = 12;
  int player_x = 1;
  int player_y = 1;
  std::vector<std::string> grid_rows;
  std::vector<FixedEnemySpec> enemies;
  std::vector<FixedFactorySpec> factories;
  std::vector<FixedStatusSpec> statuses;
};

class FixedLevelStrategy {
 public:
  explicit FixedLevelStrategy(const std::string& filename = "levels.txt");

  static constexpr StrategyKind GetKind() { return StrategyKind::kFixed; }
  std::string GetModeName() const { return "Fixed Levels"; }

  bool HasLevel(int level_number) const;
  bool SetupLevel(Game& game, std::shared_ptr<Robot>& existing_player, int level_number);

 private:
  void LoadFromFile(const std::string& filename);
  void CreateDefaultLevelsFile(const std::string& filename) const;

  std::vector<FixedLevelData> levels_;
};

namespace RandomLevelHelper {
  bool GenerateScaledRandomLevel(Game& game, std::shared_ptr<Robot>& existing_player, int level_number);
}

template <int MaxLevels>
class RandomLevelStrategy {
  static_assert(MaxLevels >= 1, "MaxLevels must be at least 1");

 public:
  static constexpr StrategyKind GetKind() { return StrategyKind::kRandom; }
  std::string GetModeName() const {
    return "Random (" + std::to_string(MaxLevels) + " Levels)";
  }

  bool HasLevel(int level_number) const {
    return level_number >= 1 && level_number <= MaxLevels;
  }

  bool SetupLevel(Game& game, std::shared_ptr<Robot>& existing_player, int level_number) {
    if (!HasLevel(level_number)) return false;
    return RandomLevelHelper::GenerateScaledRandomLevel(game, existing_player, level_number);
  }
};

class EndlessLevelStrategy {
 public:
  static constexpr StrategyKind GetKind() { return StrategyKind::kEndless; }
  std::string GetModeName() const { return "Endless Mode"; }

  bool HasLevel(int level_number) const { return level_number >= 1; }
  bool SetupLevel(Game& game, std::shared_ptr<Robot>& existing_player, int level_number) {
    return RandomLevelHelper::GenerateScaledRandomLevel(game, existing_player, level_number);
  }
};