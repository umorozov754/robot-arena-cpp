#include "Game.h"
#include "Abilities.h"
#include "Logger.h"
#include "Statuses.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <utility>

Game::Game(int map_width, int map_height)
    : map_(map_width, map_height),
      player_(nullptr),
      state_(GameState::kInProgress),
      moves_count_(1),
      difficulty_(GameDifficulty::kNormal),
      ability_used_this_turn_(false) {
  map_.GenerateCellStatuses(0);
}

void Game::SetDifficultyConfig(GameDifficulty difficulty,
                               const std::vector<GameModifier>& modifiers) {
  difficulty_ = difficulty;
  modifiers_ = modifiers;
}

GameDifficulty Game::GetDifficulty() const { return difficulty_; }

const std::vector<GameModifier>& Game::GetModifiers() const { return modifiers_; }

bool Game::HasModifier(GameModifier mod) const {
  return std::find(modifiers_.begin(), modifiers_.end(), mod) != modifiers_.end();
}

bool Game::WasAbilityUsedThisTurn() const { return ability_used_this_turn_; }

void Game::SetAbilityUsedThisTurn(bool used) { ability_used_this_turn_ = used; }

void Game::ResetLevel(int map_width, int map_height, bool random_terrain, int status_density_bonus) {
  enemies_.clear();
  factories_.clear();
  state_ = GameState::kInProgress;
  moves_count_ = 1;
  ability_used_this_turn_ = false;

  if (random_terrain) {
    map_.ResetRandom(map_width, map_height, status_density_bonus);
  } else {
    map_.ResetEmpty(map_width, map_height);
  }
}

bool Game::AddPlayerRobot(int x, int y) {
  if (!map_.IsCellWalkable(x, y)) return false;

  player_ = std::make_shared<Robot>(100, 100, 15, 2, Team::kPlayer, x, y);
  map_.GetCell(x, y)->SetOccupant(player_);

  map_.UpdateVisibility(x, y, player_->GetSpeed());
  return true;
}

bool Game::PlaceExistingPlayer(std::shared_ptr<Robot> player, int x, int y) {
  if (!player || !map_.IsCellWalkable(x, y)) return false;

  player_ = player;
  player_->SetPosition(x, y);
  map_.GetCell(x, y)->SetOccupant(player_);
  map_.UpdateVisibility(x, y, player_->GetSpeed());
  return true;
}

bool Game::AddEnemyRobot(int x, int y, int rank) {
  if (!map_.IsCellWalkable(x, y)) return false;

  int base_hp = 40;
  int base_atk = 8;
  int effective_rank = rank;

  if (difficulty_ == GameDifficulty::kEasy) {
    base_hp = 30;
    base_atk = 6;
  } else if (difficulty_ == GameDifficulty::kHard) {
    base_hp = 55;
    base_atk = 11;
    effective_rank += 1;
  }

  auto enemy = std::make_shared<Robot>(base_hp, 50, base_atk, 2, Team::kEnemy, x, y);
  enemy->SetInitialRank(effective_rank);
  AssignRandomEnemyAbility(*enemy, effective_rank);

  map_.GetCell(x, y)->SetOccupant(enemy);
  enemies_.push_back(enemy);
  return true;
}

void Game::AddExistingEnemy(std::shared_ptr<Robot> enemy) {
  if (!enemy) return;
  Cell* cell = map_.GetCell(enemy->GetPositionX(), enemy->GetPositionY());
  if (cell) {
    cell->SetOccupant(enemy);
  }
  enemies_.push_back(enemy);
}

bool Game::AddFactory(int x, int y, int spawn_interval, int spawn_rank, int move_count) {
  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      Cell* cell = map_.GetCell(x + dx, y + dy);
      if (!cell || cell->GetCellType() == CellType::kWall || cell->IsOccupied()) {
        return false;
      }
    }
  }

  for (int dy = 0; dy < 2; ++dy) {
    for (int dx = 0; dx < 2; ++dx) {
      Cell* cell = map_.GetCell(x + dx, y + dy);
      if (cell) {
        cell->SetCellType(CellType::kFactory);
      }
    }
  }

  factories_.push_back(std::make_unique<RobotFactory>(x, y, spawn_interval, spawn_rank, move_count));
  return true;
}

void Game::AssignRandomEnemyAbility(Robot& enemy, int rank) {
  static std::random_device rd;
  static std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(0, 1);

  std::unique_ptr<IAbility> ability;
  if (dist(gen) == 0) {
    ability = std::make_unique<HealAbility>(enemy);
  } else {
    ability = std::make_unique<TeleportAbility>(enemy, map_);
  }
  for (int i = 1; i < rank; ++i) {
    ability->Upgrade();
  }
  enemy.AddAbility(std::move(ability));
}

bool Game::UsePlayerAbility(size_t ability_index, int target_x, int target_y) {
  if (state_ != GameState::kInProgress || !player_ || player_->GetHealth() <= 0) return false;

  if (HasModifier(GameModifier::kOneAbilityPerTurn) && ability_used_this_turn_) {
    GameLogger::Log(LogLevel::kGameError,
                    "Player tried to use a second ability in the same turn.");
    return false;
  }

  const auto& abilities = player_->GetAbilities();
  std::string ab_name = (ability_index < abilities.size() && abilities[ability_index])
                            ? abilities[ability_index]->GetName()
                            : "Unknown";

  bool success = player_->UseAbility(ability_index, target_x, target_y);
  if (success) {
    ability_used_this_turn_ = true;
    GameLogger::Log(LogLevel::kGameInfo,
                    "Player used ability '" + ab_name + "' with target offset (" +
                    std::to_string(target_x) + ", " + std::to_string(target_y) + ").");
    map_.UpdateVisibility(player_->GetPositionX(), player_->GetPositionY(), player_->GetSpeed());
    CleanupDeadRobots();
    CheckGameState();
  } else {
    GameLogger::Log(LogLevel::kGameError,
                    "Player failed to use ability '" + ab_name + "' with target offset (" +
                    std::to_string(target_x) + ", " + std::to_string(target_y) +
                    ") (invalid target, insufficient energy, or blocked by status).");
  }
  return success;
}

void Game::ApplyRandomStatusToPlayer() {
  if (!player_) return;

  static std::random_device rd;
  static std::mt19937 gen(rd());
  std::uniform_int_distribution<int> dist(0, 4);

  switch (dist(gen)) {
    case 0:
      player_->AddStatus(std::make_unique<SlowStatus>(2));
      GameLogger::Log(LogLevel::kGameInfo, "Modifier applied random status to player: Slow.");
      break;
    case 1:
      player_->AddStatus(std::make_unique<BurnStatus>(3, 5));
      GameLogger::Log(LogLevel::kGameInfo, "Modifier applied random status to player: Burn.");
      break;
    case 2:
      player_->AddStatus(std::make_unique<ShieldStatus>(10));
      GameLogger::Log(LogLevel::kGameInfo, "Modifier applied random status to player: Shield.");
      break;
    case 3:
      player_->AddStatus(std::make_unique<OverloadStatus>());
      GameLogger::Log(LogLevel::kGameInfo, "Modifier applied random status to player: Overload.");
      break;
    case 4:
      player_->AddStatus(std::make_unique<AttackBoostStatus>(2, 4));
      GameLogger::Log(LogLevel::kGameInfo, "Modifier applied random status to player: Attack Boost.");
      break;
  }
}

bool Game::PlayerMove(Direction direction, std::string& out_message) {
  if (state_ != GameState::kInProgress || !player_ || player_->GetHealth() <= 0) return false;
  if (!player_->CanMove()) {
    out_message = "Cannot move! You are slowed by a status effect.";
    GameLogger::Log(LogLevel::kGameError, "Player failed to move: slowed by status effect.");
    EndMove();
    return true;
  }

  auto get_next_coords = [](int x, int y, Direction dir) -> std::pair<int, int> {
    switch (dir) {
      case Direction::kUp:    return {x, y - 1};
      case Direction::kDown:  return {x, y + 1};
      case Direction::kLeft:  return {x - 1, y};
      case Direction::kRight: return {x + 1, y};
    }
    return {x, y};
  };

  bool made_any_move = false;

  while (player_->GetMovePoints() > 0) {
    int prev_x = player_->GetPositionX();
    int prev_y = player_->GetPositionY();
    auto [next_x, next_y] = get_next_coords(prev_x, prev_y, direction);

    std::string step_msg;
    bool step_success = Move::TryToMove(*player_, direction, map_, &step_msg);

    if (!step_success) {
      if (!made_any_move) {
        if (!map_.IsValidPosition(next_x, next_y)) {
          GameLogger::Log(LogLevel::kGameError,
                          "Player attempted to move out of map bounds to (" +
                          std::to_string(next_x) + ", " + std::to_string(next_y) + ").");
        } else {
          const Cell* target_cell = map_.GetCell(next_x, next_y);
          if (target_cell && target_cell->GetCellType() == CellType::kWall) {
            GameLogger::Log(LogLevel::kGameError,
                            "Player attempted to move into a wall at (" +
                            std::to_string(next_x) + ", " + std::to_string(next_y) + ").");
          } else if (target_cell && target_cell->GetCellType() == CellType::kFactory) {
            GameLogger::Log(LogLevel::kGameError,
                            "Player attempted to move into a factory at (" +
                            std::to_string(next_x) + ", " + std::to_string(next_y) + ").");
          } else {
            GameLogger::Log(LogLevel::kGameError,
                            "Player failed to move to (" +
                            std::to_string(next_x) + ", " + std::to_string(next_y) + ").");
          }
        }
      }
      break;
    }

    made_any_move = true;
    if (player_->GetPositionX() == prev_x && player_->GetPositionY() == prev_y) {
      GameLogger::Log(LogLevel::kGameInfo,
                      "Player interacted with target at (" +
                      std::to_string(next_x) + ", " + std::to_string(next_y) + ").");
    } else {
      GameLogger::Log(LogLevel::kGameInfo,
                      "Player moved from (" + std::to_string(prev_x) + ", " + std::to_string(prev_y) +
                      ") to (" + std::to_string(player_->GetPositionX()) + ", " +
                      std::to_string(player_->GetPositionY()) + ").");
    }

    if (!step_msg.empty()) {
      out_message = step_msg;
    }
    map_.UpdateVisibility(player_->GetPositionX(), player_->GetPositionY(), player_->GetSpeed());
  }

  if (made_any_move) {
    EndMove();
    return true;
  }

  return false;
}

void Game::EndMove() {
  CleanupDeadRobots();
  CheckGameState();

  if (state_ != GameState::kInProgress) return;

  EnemyMove();

  for (auto& factory : factories_) {
    factory->UpdateAndTrySpawn(*this);
  }

  CleanupDeadRobots();

  if (player_ && player_->GetHealth() > 0) {
    player_->ProcessTurnEnd();
    player_->RestoreEnergy(kEnergyRegenPerTurn);
    player_->ResetMovePoints();

    if (HasModifier(GameModifier::kRandomStatusEachTurn)) {
      ApplyRandomStatusToPlayer();
    }
  }

  for (auto& enemy : enemies_) {
    if (enemy) {
      enemy->ProcessTurnEnd();
      enemy->RestoreEnergy(kEnergyRegenPerTurn);
      enemy->ResetMovePoints();
    }
  }

  ability_used_this_turn_ = false;
  CleanupDeadRobots();
  CheckGameState();
  GameLogger::Log(LogLevel::kGameInfo, "Turn " + std::to_string(moves_count_) + " ended.");
  ++moves_count_;
}

void Game::EnemyMove() {
  if (!player_) return;

  int player_x = player_->GetPositionX();
  int player_y = player_->GetPositionY();

  for (auto& enemy : enemies_) {
    while (enemy->GetMovePoints() > 0) {
      int enemy_x = enemy->GetPositionX();
      int enemy_y = enemy->GetPositionY();

      Direction best_dir = Direction::kUp;

      if (std::abs(player_x - enemy_x) > std::abs(player_y - enemy_y)) {
        best_dir = (player_x > enemy_x) ? Direction::kRight : Direction::kLeft;
      } else {
        best_dir = (player_y > enemy_y) ? Direction::kDown : Direction::kUp;
      }

      bool moved = Move::TryToMove(*enemy, best_dir, map_);

      if (moved) {
        GameLogger::Log(LogLevel::kGameInfo,
                        "Enemy at (" + std::to_string(enemy_x) + ", " + std::to_string(enemy_y) +
                        ") acted toward (" + std::to_string(enemy->GetPositionX()) + ", " +
                        std::to_string(enemy->GetPositionY()) + ").");
      } else {
        enemy->UseMovePoints(enemy->GetMovePoints());
        break;
      }
    }
  }
}

void Game::CleanupDeadRobots() {
  for (auto it = enemies_.begin(); it != enemies_.end(); ) {
    if ((*it)->GetHealth() <= 0) {
      Cell* cell = map_.GetCell((*it)->GetPositionX(), (*it)->GetPositionY());
      if (cell != nullptr && cell->GetOccupant() == *it) {
        cell->ClearOccupant();
      }
      it = enemies_.erase(it);
    } else {
      ++it;
    }
  }
}

void Game::CheckGameState() {
  if (!player_ || player_->GetHealth() <= 0 || player_->GetEnergy() < 6) {
    state_ = GameState::kPlayerLost;
  } else if (enemies_.empty()) {
    state_ = GameState::kPlayerWon;
  }
}

void Game::RefreshGameState() {
  CheckGameState();
}

Map& Game::GetMap() { return map_; }
const Map& Game::GetMap() const { return map_; }
std::shared_ptr<Robot> Game::GetPlayer() { return player_; }
std::shared_ptr<const Robot> Game::GetPlayer() const { return player_; }
const std::vector<std::shared_ptr<Robot>>& Game::GetEnemies() const { return enemies_; }
const std::vector<std::unique_ptr<RobotFactory>>& Game::GetFactories() const { return factories_; }
GameState Game::GetState() const { return state_; }
int Game::GetMoveCount() const { return moves_count_; }
void Game::SetMoveCount(int count) { moves_count_ = count; }