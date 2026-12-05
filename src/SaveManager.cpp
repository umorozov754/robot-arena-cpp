#include "SaveManager.h"
#include "Abilities.h"
#include "Items.h"
#include "Statuses.h"
#include <fstream>
#include <set>
#include <utility>

namespace {

std::string EncodeName(const std::string& name) {
  std::string res = name;
  for (char& c : res) {
    if (c == ' ') c = '_';
  }
  return res;
}

std::string DecodeName(const std::string& name) {
  std::string res = name;
  for (char& c : res) {
    if (c == '_') c = ' ';
  }
  return res;
}

bool IsValidAbilityName(const std::string& name) {
  return name == "AoE Attack" || name == "Ranged Attack" ||
         name == "Heal" || name == "Teleport";
}

bool IsValidStatusData(const SavedStatusData& st, bool allow_item_pickup) {
  if (st.type == "SLOW") return st.param1 >= 1 && st.param2 == 0;
  if (st.type == "OVERLOAD") return st.param1 == 0 && st.param2 == 0;
  if (st.type == "BURN") return st.param1 >= 1 && st.param2 >= 1;
  if (st.type == "SHIELD") return st.param1 >= 1 && st.param2 == 0;
  if (st.type == "ATTACK_BOOST") return st.param1 >= 1 && st.param2 >= 1;
  if (allow_item_pickup &&
      (st.type == "ITEM_HEALTH" || st.type == "ITEM_ENERGY" || st.type == "ITEM_ATTACK")) {
    return st.param1 == 0 && st.param2 == 0;
  }
  return false;
}

bool IsValidItemTag(const std::string& tag) {
  return tag == "HEALTH" || tag == "ENERGY" || tag == "ATTACK";
}

std::unique_ptr<IStatus> CreateStatusFromData(const SavedStatusData& st) {
  if (st.type == "SLOW") return std::make_unique<SlowStatus>(st.param1);
  if (st.type == "OVERLOAD") return std::make_unique<OverloadStatus>();
  if (st.type == "BURN") return std::make_unique<BurnStatus>(st.param1, st.param2);
  if (st.type == "SHIELD") return std::make_unique<ShieldStatus>(st.param1);
  if (st.type == "ATTACK_BOOST") return std::make_unique<AttackBoostStatus>(st.param1, st.param2);
  if (st.type == "ITEM_HEALTH") return std::make_unique<ItemPickupStatus>(std::make_unique<HealthItem>());
  if (st.type == "ITEM_ENERGY") return std::make_unique<ItemPickupStatus>(std::make_unique<EnergyItem>());
  if (st.type == "ITEM_ATTACK") return std::make_unique<ItemPickupStatus>(std::make_unique<AttackItem>());
  return nullptr;
}

void WriteRobot(std::ostream& out, const Robot& robot) {
  out << robot.GetPositionX() << " " << robot.GetPositionY() << " "
      << robot.GetMaxHealth() << " " << robot.GetHealth() << " "
      << robot.GetMaxEnergy() << " " << robot.GetEnergy() << " "
      << robot.GetAttack() << " " << robot.GetSpeed() << " "
      << robot.GetRank() << " " << robot.GetCurrentExperience() << " "
      << robot.GetExperienceToRankUp() << " " << robot.GetPendingRankUps() << " "
      << robot.GetMovePoints() << "\n";

  const auto& abilities = robot.GetAbilities();
  out << "ABILITIES " << abilities.size() << "\n";
  for (const auto& ab : abilities) {
    out << EncodeName(ab->GetName()) << " " << ab->GetLevel() << "\n";
  }

  const auto& statuses = robot.GetStatuses();
  out << "STATUSES " << statuses.size() << "\n";
  for (const auto& st : statuses) {
    out << st->Serialize() << "\n";
  }

  const auto& inv = robot.GetInventory();
  out << "INVENTORY " << inv.size() << "\n";
  for (const auto& item : inv) {
    std::string tag = "HEALTH";
    if (item->GetName().find("Energy") != std::string::npos) tag = "ENERGY";
    else if (item->GetName().find("Attack") != std::string::npos) tag = "ATTACK";
    out << tag << "\n";
  }
}

bool ParseRobot(std::istream& in, SavedRobotData& out_robot, std::string& out_error) {
  if (!(in >> out_robot.x >> out_robot.y >> out_robot.max_health >> out_robot.health >>
        out_robot.max_energy >> out_robot.energy >> out_robot.attack >> out_robot.speed >>
        out_robot.rank >> out_robot.current_exp >> out_robot.exp_to_rank_up >>
        out_robot.pending_rank_ups >> out_robot.move_points)) {
    out_error = "Corrupted robot stats block.";
    return false;
  }

  if (out_robot.max_health < 1 || out_robot.health < 0 || out_robot.health > out_robot.max_health ||
      out_robot.max_energy < 1 || out_robot.energy < 0 || out_robot.energy > out_robot.max_energy ||
      out_robot.attack < 1 || out_robot.speed < 1 || out_robot.rank < 1 ||
      out_robot.current_exp < 0 || out_robot.exp_to_rank_up < 1 ||
      out_robot.pending_rank_ups < 0 || out_robot.move_points < 0 ||
      out_robot.move_points > out_robot.speed) {
    out_error = "Invalid robot stat values.";
    return false;
  }

  std::string section;
  int count = 0;

  if (!(in >> section >> count) || section != "ABILITIES" || count < 0 || count > 10) {
    out_error = "Invalid ABILITIES section.";
    return false;
  }
  for (int i = 0; i < count; ++i) {
    std::string ab_name;
    int level = 1;
    if (!(in >> ab_name >> level)) {
      out_error = "Corrupted ability entry.";
      return false;
    }
    std::string decoded = DecodeName(ab_name);
    if (!IsValidAbilityName(decoded) || level < 1 || level > 50) {
      out_error = "Unknown ability or invalid ability level: " + decoded;
      return false;
    }
    out_robot.abilities.push_back({decoded, level});
  }

  if (!(in >> section >> count) || section != "STATUSES" || count < 0 || count > 20) {
    out_error = "Invalid STATUSES section on robot.";
    return false;
  }
  for (int i = 0; i < count; ++i) {
    SavedStatusData st{};
    if (!(in >> st.type >> st.param1 >> st.param2) || !IsValidStatusData(st, false)) {
      out_error = "Invalid status on robot.";
      return false;
    }
    out_robot.statuses.push_back(std::move(st));
  }

  if (!(in >> section >> count) || section != "INVENTORY" || count < 0 || count > 100) {
    out_error = "Invalid INVENTORY section.";
    return false;
  }
  for (int i = 0; i < count; ++i) {
    std::string item_tag;
    if (!(in >> item_tag) || !IsValidItemTag(item_tag)) {
      out_error = "Invalid inventory item.";
      return false;
    }
    out_robot.inventory.push_back(std::move(item_tag));
  }

  return true;
}

void BuildRobotFromData(const SavedRobotData& data, Robot& robot, Map& map) {
  robot.SetPosition(data.x, data.y);
  robot.RestoreStats(data.max_health, data.health, data.max_energy, data.energy,
                     data.attack, data.speed, data.rank, data.current_exp,
                     data.exp_to_rank_up, data.pending_rank_ups, data.move_points);

  for (const auto& ab_data : data.abilities) {
    std::unique_ptr<IAbility> ab;
    if (ab_data.name == "AoE Attack") ab = std::make_unique<AoEAttackAbility>(robot, map);
    else if (ab_data.name == "Ranged Attack") ab = std::make_unique<RangedAttackAbility>(robot, map);
    else if (ab_data.name == "Heal") ab = std::make_unique<HealAbility>(robot);
    else if (ab_data.name == "Teleport") ab = std::make_unique<TeleportAbility>(robot, map);

    if (ab) {
      for (int l = 1; l < ab_data.level; ++l) {
        ab->Upgrade();
      }
      robot.AddAbility(std::move(ab));
    }
  }

  for (const auto& st_data : data.statuses) {
    auto st = CreateStatusFromData(st_data);
    if (st) robot.AddStatus(std::move(st));
  }

  for (const auto& item_tag : data.inventory) {
    if (item_tag == "HEALTH") robot.AddItem(std::make_unique<HealthItem>());
    else if (item_tag == "ENERGY") robot.AddItem(std::make_unique<EnergyItem>());
    else if (item_tag == "ATTACK") robot.AddItem(std::make_unique<AttackItem>());
  }
}

} 

bool SaveManager::SaveGame(const std::string& filename, const Game& game,
                           StrategyKind kind, int current_level) {
  auto player = game.GetPlayer();
  if (!player) return false;

  std::ofstream out(filename);
  if (!out.is_open()) return false;

  out << "SAVE_V1\n";
  out << static_cast<int>(kind) << " " << current_level << " " << game.GetMoveCount() << "\n";
  out << static_cast<int>(game.GetDifficulty()) << " "
    << (game.WasAbilityUsedThisTurn() ? 1 : 0) << " "
    << game.GetModifiers().size();
  for (GameModifier mod : game.GetModifiers()) {
    out << " " << static_cast<int>(mod);
  }
  out << "\n";

  const Map& map = game.GetMap();
  out << "MAP " << map.GetWidth() << " " << map.GetHeight() << "\n";
  for (int y = 0; y < map.GetHeight(); ++y) {
    for (int x = 0; x < map.GetWidth(); ++x) {
      const Cell* cell = map.GetCell(x, y);
      out << static_cast<int>(cell->GetCellType()) << " "
          << cell->GetMoveCost() << " "
          << (cell->IsDiscovered() ? 1 : 0) << " "
          << (cell->IsVisible() ? 1 : 0) << " "
          << cell->GetStatuses().size() << "\n";
      for (const auto& st : cell->GetStatuses()) {
        out << st->Serialize() << "\n";
      }
    }
  }

  out << "PLAYER\n";
  WriteRobot(out, *player);

  const auto& enemies = game.GetEnemies();
  out << "ENEMIES " << enemies.size() << "\n";
  for (const auto& enemy : enemies) {
    WriteRobot(out, *enemy);
  }

  const auto& factories = game.GetFactories();
  out << "FACTORIES " << factories.size() << "\n";
  for (const auto& f : factories) {
    out << f->GetPositionX() << " " << f->GetPositionY() << " "
        << f->GetSpawnInterval() << " " << f->GetSpawnRank() << " "
        << f->GetMoveCount() << "\n";
  }

  return out.good();
}

bool SaveManager::LoadAndValidate(const std::string& filename, SaveData& out_data,
                                  std::string& out_error) {
  std::ifstream in(filename);
  if (!in.is_open()) {
    out_error = "Cannot open file: " + filename;
    return false;
  }

  SaveData data;
  std::string header;
  int kind_int = -1;
  if (!(in >> header >> kind_int >> data.level >> data.move_count) || header != "SAVE_V1") {
    out_error = "Invalid save file header.";
    return false;
  }

  if (kind_int < 0 || kind_int > 2) {
    out_error = "Invalid strategy type in save file.";
    return false;
  }
  data.kind = static_cast<StrategyKind>(kind_int);

  if (data.level < 1 || data.move_count < 1) {
    out_error = "Invalid level or move counter.";
    return false;
  }

  int diff_int = 0, used_int = 0;
  size_t mod_count = 0;
  if (!(in >> diff_int >> used_int >> mod_count) ||
      diff_int < 0 || diff_int > 2 ||
      (used_int != 0 && used_int != 1) ||
      mod_count > 4) {
    out_error = "Invalid difficulty or modifier header.";
    return false;
  }

  data.difficulty = static_cast<GameDifficulty>(diff_int);
  data.ability_used_this_turn = (used_int == 1);
  data.modifiers.clear();

  for (size_t i = 0; i < mod_count; ++i) {
    int mod_int = 0;
    if (!(in >> mod_int) || mod_int < 0 || mod_int > 3) {
      out_error = "Invalid modifier ID in save file.";
      return false;
    }
    data.modifiers.push_back(static_cast<GameModifier>(mod_int));
  }
  
  std::string tag;
  if (!(in >> tag >> data.map_width >> data.map_height) || tag != "MAP") {
    out_error = "Missing or corrupted MAP header.";
    return false;
  }

  if (data.map_width < Map::kMinSize || data.map_width > Map::kMaxSize ||
      data.map_height < Map::kMinSize || data.map_height > Map::kMaxSize) {
    out_error = "Map dimensions out of allowed range.";
    return false;
  }

  const size_t total_cells = static_cast<size_t>(data.map_width) * static_cast<size_t>(data.map_height);
  data.cells.reserve(total_cells);

  for (size_t i = 0; i < total_cells; ++i) {
    int type_int = -1, move_cost = 0, disc = -1, vis = -1, st_count = -1;
    if (!(in >> type_int >> move_cost >> disc >> vis >> st_count)) {
      out_error = "Unexpected end of file while reading map cells.";
      return false;
    }

    if (type_int < 0 || type_int > 2 || move_cost < 1 || move_cost > 20 ||
        (disc != 0 && disc != 1) || (vis != 0 && vis != 1) ||
        st_count < 0 || st_count > 10) {
      out_error = "Invalid cell properties in save file.";
      return false;
    }

    SavedCellData cell{};
    cell.type = type_int;
    cell.move_cost = move_cost;
    cell.discovered = (disc == 1);
    cell.visible = (vis == 1);

    for (int s = 0; s < st_count; ++s) {
      SavedStatusData st{};
      if (!(in >> st.type >> st.param1 >> st.param2) || !IsValidStatusData(st, true)) {
        out_error = "Invalid status on map cell.";
        return false;
      }
      cell.statuses.push_back(std::move(st));
    }

    data.cells.push_back(std::move(cell));
  }

  if (!(in >> tag) || tag != "PLAYER") {
    out_error = "Missing PLAYER section.";
    return false;
  }
  if (!ParseRobot(in, data.player, out_error)) {
    return false;
  }

  auto is_passable_tile = [&](int x, int y) -> bool {
    if (x < 0 || x >= data.map_width || y < 0 || y >= data.map_height) return false;
    const auto& cell = data.cells[static_cast<size_t>(y) * data.map_width + x];
    return cell.type == static_cast<int>(CellType::kFree);
  };

  if (!is_passable_tile(data.player.x, data.player.y)) {
    out_error = "Player position is out of bounds or on an impassable cell.";
    return false;
  }

  std::set<std::pair<int, int>> occupied_positions;
  occupied_positions.insert({data.player.x, data.player.y});

  int enemy_count = -1;
  if (!(in >> tag >> enemy_count) || tag != "ENEMIES" || enemy_count < 0 || enemy_count > 500) {
    out_error = "Invalid ENEMIES section.";
    return false;
  }

  for (int i = 0; i < enemy_count; ++i) {
    SavedRobotData enemy{};
    if (!ParseRobot(in, enemy, out_error)) {
      return false;
    }
    if (enemy.health < 1) {
      out_error = "Saved enemy has zero health.";
      return false;
    }
    if (!is_passable_tile(enemy.x, enemy.y)) {
      out_error = "Enemy position is out of bounds or on an impassable cell.";
      return false;
    }
    if (!occupied_positions.insert({enemy.x, enemy.y}).second) {
      out_error = "Multiple robots occupy the same cell in save file.";
      return false;
    }
    data.enemies.push_back(std::move(enemy));
  }

  int factory_count = -1;
  if (!(in >> tag >> factory_count) || tag != "FACTORIES" || factory_count < 0 || factory_count > 100) {
    out_error = "Invalid FACTORIES section.";
    return false;
  }

  for (int i = 0; i < factory_count; ++i) {
    SavedFactoryData f{};
    if (!(in >> f.x >> f.y >> f.spawn_interval >> f.spawn_rank >> f.move_count)) {
      out_error = "Corrupted factory entry.";
      return false;
    }
    if (f.spawn_interval < 1 || f.spawn_rank < 1 || f.move_count < 0) {
      out_error = "Invalid factory parameters.";
      return false;
    }
    for (int dy = 0; dy < 2; ++dy) {
      for (int dx = 0; dx < 2; ++dx) {
        int fx = f.x + dx;
        int fy = f.y + dy;
        if (fx < 0 || fx >= data.map_width || fy < 0 || fy >= data.map_height) {
          out_error = "Factory is out of map bounds.";
          return false;
        }
        const auto& cell = data.cells[static_cast<size_t>(fy) * data.map_width + fx];
        if (cell.type == static_cast<int>(CellType::kWall) ||
            occupied_positions.count({fx, fy}) > 0) {
          out_error = "Factory overlaps a wall or a robot.";
          return false;
        }
      }
    }
    data.factories.push_back(f);
  }

  std::string trailing_token;
  if (in >> trailing_token) {
    out_error = "Unexpected trailing data at the end of save file.";
    return false;
  }

  out_data = std::move(data);
  return true;
}

void SaveManager::ApplySaveData(const SaveData& data, Game& game) {
  game.SetDifficultyConfig(data.difficulty, data.modifiers);
  game.ResetLevel(data.map_width, data.map_height, false, 0);
  game.SetAbilityUsedThisTurn(data.ability_used_this_turn);
  game.SetMoveCount(data.move_count);
  Map& map = game.GetMap();

  for (int y = 0; y < data.map_height; ++y) {
    for (int x = 0; x < data.map_width; ++x) {
      const auto& c_data = data.cells[static_cast<size_t>(y) * data.map_width + x];
      Cell* cell = map.GetCell(x, y);
      cell->SetCellType(static_cast<CellType>(c_data.type));
      cell->SetMoveCost(c_data.move_cost);
      cell->SetDiscovered(c_data.discovered);
      cell->SetVisible(c_data.visible);

      for (const auto& st_data : c_data.statuses) {
        auto st = CreateStatusFromData(st_data);
        if (st) cell->AddStatus(std::move(st));
      }
    }
  }

  auto player = std::make_shared<Robot>(100, 100, 15, 2, Team::kPlayer, 0, 0);
  BuildRobotFromData(data.player, *player, map);
  game.PlaceExistingPlayer(player, player->GetPositionX(), player->GetPositionY());

  for (const auto& e_data : data.enemies) {
    auto enemy = std::make_shared<Robot>(40, 50, 8, 2, Team::kEnemy, 0, 0);
    BuildRobotFromData(e_data, *enemy, map);
    game.AddExistingEnemy(enemy);
  }

  for (const auto& f_data : data.factories) {
    game.AddFactory(f_data.x, f_data.y, f_data.spawn_interval, f_data.spawn_rank, f_data.move_count);
  }

  game.RefreshGameState();
}