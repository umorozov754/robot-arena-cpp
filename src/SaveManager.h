#pragma once
#include <string>
#include <vector>
#include "Game.h"
#include "LevelStrategies.h"
#include "Difficulty.h"

struct SavedStatusData {
  std::string type;
  int param1 = 0;
  int param2 = 0;
};

struct SavedAbilityData {
  std::string name;
  int level = 1;
};

struct SavedRobotData {
  int x = 0;
  int y = 0;
  int max_health = 100;
  int health = 100;
  int max_energy = 100;
  int energy = 100;
  int attack = 1;
  int speed = 1;
  int rank = 1;
  int current_exp = 0;
  int exp_to_rank_up = 10;
  int pending_rank_ups = 0;
  int move_points = 1;
  std::vector<SavedAbilityData> abilities;
  std::vector<SavedStatusData> statuses;
  std::vector<std::string> inventory;
};

struct SavedCellData {
  int type = 1;
  int move_cost = 1;
  bool discovered = false;
  bool visible = false;
  std::vector<SavedStatusData> statuses;
};

struct SavedFactoryData {
  int x = 0;
  int y = 0;
  int spawn_interval = 5;
  int spawn_rank = 1;
  int move_count = 0;
};

struct SaveData {
  StrategyKind kind = StrategyKind::kFixed;
  int level = 1;
  int move_count = 1;
  GameDifficulty difficulty = GameDifficulty::kNormal;
  std::vector<GameModifier> modifiers;
  bool ability_used_this_turn = false;
  int map_width = 20;
  int map_height = 20;
  std::vector<SavedCellData> cells;
  SavedRobotData player;
  std::vector<SavedRobotData> enemies;
  std::vector<SavedFactoryData> factories;
};

class SaveManager {
 public:
  static bool SaveGame(const std::string& filename, const Game& game,
                       StrategyKind kind, int current_level);

  static bool LoadAndValidate(const std::string& filename, SaveData& out_data,
                              std::string& out_error);

  static void ApplySaveData(const SaveData& data, Game& game);
};