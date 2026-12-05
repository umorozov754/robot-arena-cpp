#pragma once
#include <memory>
#include <string>
#include <vector>

#include "Difficulty.h"
#include "Map.h"
#include "Move.h"
#include "Robot.h"
#include "RobotFactory.h"

enum class GameState {
  kInProgress,
  kPlayerWon,
  kPlayerLost
};

class Game {
 public:
  static constexpr int kEnergyRegenPerTurn = 10;

  Game(int map_width, int map_height);

  void SetDifficultyConfig(GameDifficulty difficulty, const std::vector<GameModifier>& modifiers);
  GameDifficulty GetDifficulty() const;
  const std::vector<GameModifier>& GetModifiers() const;
  bool HasModifier(GameModifier mod) const;
  bool WasAbilityUsedThisTurn() const;
  void SetAbilityUsedThisTurn(bool used);

  void ResetLevel(int map_width, int map_height, bool random_terrain = true, int status_density_bonus = 0);

  bool AddPlayerRobot(int x, int y);
  bool PlaceExistingPlayer(std::shared_ptr<Robot> player, int x, int y);

  bool AddEnemyRobot(int x, int y, int rank = 1);
  void AddExistingEnemy(std::shared_ptr<Robot> enemy);

  bool AddFactory(int x, int y, int spawn_interval, int spawn_rank = 1, int move_count = 0);

  bool UsePlayerAbility(size_t ability_index, int target_x = 0, int target_y = 0);
  bool PlayerMove(Direction direction, std::string& out_message);
  void EndMove();
  void RefreshGameState();

  Map& GetMap();
  const Map& GetMap() const;

  std::shared_ptr<Robot> GetPlayer();
  std::shared_ptr<const Robot> GetPlayer() const;

  const std::vector<std::shared_ptr<Robot>>& GetEnemies() const;
  const std::vector<std::unique_ptr<RobotFactory>>& GetFactories() const;

  GameState GetState() const;
  int GetMoveCount() const;
  void SetMoveCount(int count);

 private:
  void EnemyMove();
  void CleanupDeadRobots();
  void CheckGameState();
  void AssignRandomEnemyAbility(Robot& enemy, int rank);
  void ApplyRandomStatusToPlayer();

  Map map_;
  std::shared_ptr<Robot> player_;
  std::vector<std::shared_ptr<Robot>> enemies_;
  std::vector<std::unique_ptr<RobotFactory>> factories_;
  GameState state_;
  int moves_count_;

  GameDifficulty difficulty_;
  std::vector<GameModifier> modifiers_;
  bool ability_used_this_turn_;
};