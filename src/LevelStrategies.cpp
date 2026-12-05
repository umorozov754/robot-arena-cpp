#include "LevelStrategies.h"
#include "Statuses.h"
#include "Items.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <random>

FixedLevelStrategy::FixedLevelStrategy(const std::string& filename) {
  LoadFromFile(filename);
}

void FixedLevelStrategy::CreateDefaultLevelsFile(const std::string& filename) const {
  std::ofstream out(filename);
  if (!out.is_open()) return;

  out << "LEVEL_COUNT 2\n"
      << "LEVEL\n"
      << "WIDTH 12\n"
      << "HEIGHT 12\n"
      << "PLAYER 1 1\n"
      << "GRID\n"
      << "............\n"
      << "...##.......\n"
      << "...##..22...\n"
      << "............\n"
      << "............\n"
      << "............\n"
      << "............\n"
      << "..22....##..\n"
      << "........##..\n"
      << "............\n"
      << "............\n"
      << "............\n"
      << "END_GRID\n"
      << "ENEMIES 2\n"
      << "5 4 1\n"
      << "8 8 1\n"
      << "FACTORIES 1\n"
      << "5 5 8 1\n"
      << "STATUSES 2\n"
      << "2 1 SHIELD 15 0\n"
      << "3 2 ITEM_HEALTH 0 0\n"
      << "END_LEVEL\n"
      << "LEVEL\n"
      << "WIDTH 14\n"
      << "HEIGHT 14\n"
      << "PLAYER 1 1\n"
      << "GRID\n"
      << "..............\n"
      << "..####........\n"
      << "......222.....\n"
      << "..............\n"
      << "........####..\n"
      << "..............\n"
      << "...22.........\n"
      << "..............\n"
      << "......####....\n"
      << "..............\n"
      << "..............\n"
      << "..####....22..\n"
      << "..............\n"
      << "..............\n"
      << "END_GRID\n"
      << "ENEMIES 3\n"
      << "6 3 2\n"
      << "10 7 2\n"
      << "11 11 3\n"
      << "FACTORIES 1\n"
      << "8 2 7 2\n"
      << "STATUSES 3\n"
      << "2 2 ITEM_ATTACK 0 0\n"
      << "4 4 BURN 3 5\n"
      << "7 7 ITEM_ENERGY 0 0\n"
      << "END_LEVEL\n";
}

void FixedLevelStrategy::LoadFromFile(const std::string& filename) {
  std::ifstream in(filename);
  if (!in.is_open()) {
    CreateDefaultLevelsFile(filename);
    in.open(filename);
  }
  if (!in.is_open()) return;

  levels_.clear();
  std::string token;
  while (in >> token) {
    if (token == "LEVEL") {
      FixedLevelData data;
      while (in >> token && token != "END_LEVEL") {
        if (token == "WIDTH") {
          in >> data.width;
        } else if (token == "HEIGHT") {
          in >> data.height;
        } else if (token == "PLAYER") {
          in >> data.player_x >> data.player_y;
        } else if (token == "GRID") {
          std::string row;
          while (in >> row && row != "END_GRID") {
            data.grid_rows.push_back(row);
          }
        } else if (token == "ENEMIES") {
          int count = 0;
          in >> count;
          for (int i = 0; i < count; ++i) {
            FixedEnemySpec e{};
            in >> e.x >> e.y >> e.rank;
            data.enemies.push_back(e);
          }
        } else if (token == "FACTORIES") {
          int count = 0;
          in >> count;
          for (int i = 0; i < count; ++i) {
            FixedFactorySpec f{};
            in >> f.x >> f.y >> f.interval >> f.rank;
            data.factories.push_back(f);
          }
        } else if (token == "STATUSES") {
          int count = 0;
          in >> count;
          for (int i = 0; i < count; ++i) {
            FixedStatusSpec s{};
            in >> s.x >> s.y >> s.type >> s.param1 >> s.param2;
            data.statuses.push_back(s);
          }
        }
      }
      levels_.push_back(std::move(data));
    }
  }
}

bool FixedLevelStrategy::HasLevel(int level_number) const {
  return level_number >= 1 && level_number <= static_cast<int>(levels_.size());
}


bool FixedLevelStrategy::SetupLevel(Game& game, std::shared_ptr<Robot>& existing_player, int level_number) {
  if (!HasLevel(level_number)) return false;

  const FixedLevelData& data = levels_[level_number - 1];
  game.ResetLevel(data.width, data.height, false, 0);

  Map& map = game.GetMap();
  for (int y = 0; y < std::min(data.height, static_cast<int>(data.grid_rows.size())); ++y) {
    const std::string& row = data.grid_rows[y];
    for (int x = 0; x < std::min(data.width, static_cast<int>(row.size())); ++x) {
      Cell* cell = map.GetCell(x, y);
      if (!cell) continue;
      if (row[x] == '#') {
        cell->SetCellType(CellType::kWall);
      } else if (row[x] == '2' || row[x] == ',') {
        cell->SetCellType(CellType::kFree);
        cell->SetMoveCost(2);
      }
    }
  }

  for (const auto& f : data.factories) {
    game.AddFactory(f.x, f.y, f.interval, f.rank, 0);
  }

  for (const auto& s : data.statuses) {
    Cell* cell = map.GetCell(s.x, s.y);
    if (!cell || cell->GetCellType() != CellType::kFree) continue;
    if (s.type == "SLOW") cell->AddStatus(std::make_unique<SlowStatus>(s.param1));
    else if (s.type == "BURN") cell->AddStatus(std::make_unique<BurnStatus>(s.param1, s.param2));
    else if (s.type == "SHIELD") cell->AddStatus(std::make_unique<ShieldStatus>(s.param1));
    else if (s.type == "OVERLOAD") cell->AddStatus(std::make_unique<OverloadStatus>());
    else if (s.type == "ITEM_HEALTH") cell->AddStatus(std::make_unique<ItemPickupStatus>(std::make_unique<HealthItem>()));
    else if (s.type == "ITEM_ENERGY") cell->AddStatus(std::make_unique<ItemPickupStatus>(std::make_unique<EnergyItem>()));
    else if (s.type == "ITEM_ATTACK") cell->AddStatus(std::make_unique<ItemPickupStatus>(std::make_unique<AttackItem>()));
  }

  if (!existing_player) {
    if (!game.AddPlayerRobot(data.player_x, data.player_y)) return false;
    existing_player = game.GetPlayer();
  } else {
    if (!game.PlaceExistingPlayer(existing_player, data.player_x, data.player_y)) return false;
  }

  for (const auto& e : data.enemies) {
    game.AddEnemyRobot(e.x, e.y, e.rank);
  }

  return true;
}

bool RandomLevelHelper::GenerateScaledRandomLevel(Game& game, std::shared_ptr<Robot>& existing_player, int level_number) {
  int size = std::min(32, 16 + level_number * 2);
  int status_density_bonus = (level_number - 1) * 12;
  int enemy_rank = level_number;
  int enemy_count = 2 + level_number;
  int factory_count = 1 + (level_number - 1) / 2;
  int spawn_interval = std::max(4, 11 - level_number);

  game.ResetLevel(size, size, true, status_density_bonus);
  Map& map = game.GetMap();

  int player_x = 1;
  int player_y = 1;
  Cell* start_cell = map.GetCell(player_x, player_y);
  if (start_cell) {
    start_cell->SetCellType(CellType::kFree);
    start_cell->SetMoveCost(1);
  }

  if (!existing_player) {
    if (!game.AddPlayerRobot(player_x, player_y)) return false;
    existing_player = game.GetPlayer();
  } else {
    if (!game.PlaceExistingPlayer(existing_player, player_x, player_y)) return false;
  }

  std::random_device rd;
  std::mt19937 gen(rd());
  std::uniform_int_distribution<int> x_dist(1, size - 3);
  std::uniform_int_distribution<int> y_dist(1, size - 3);

  int placed_factories = 0;
  for (int attempt = 0; attempt < 200 && placed_factories < factory_count; ++attempt) {
    int fx = x_dist(gen);
    int fy = y_dist(gen);
    if (std::abs(fx - player_x) + std::abs(fy - player_y) < 5) continue;
    if (game.AddFactory(fx, fy, spawn_interval, enemy_rank, 0)) {
      ++placed_factories;
    }
  }

  std::uniform_int_distribution<int> ex_dist(0, size - 1);
  std::uniform_int_distribution<int> ey_dist(0, size - 1);

  int placed_enemies = 0;
  for (int attempt = 0; attempt < 300 && placed_enemies < enemy_count; ++attempt) {
    int ex = ex_dist(gen);
    int ey = ey_dist(gen);
    if (std::abs(ex - player_x) + std::abs(ey - player_y) < 4) continue;
    if (game.AddEnemyRobot(ex, ey, enemy_rank)) {
      ++placed_enemies;
    }
  }

  if (placed_enemies == 0) {
    for (int y = size - 1; y >= 0; --y) {
      for (int x = size - 1; x >= 0; --x) {
        if (game.AddEnemyRobot(x, y, enemy_rank)) {
          return true;
        }
      }
    }
  }

  return true;
}