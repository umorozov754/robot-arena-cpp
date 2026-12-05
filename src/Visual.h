#pragma once
#include <string>
#include <unordered_map>
#include <format>
#include <iostream>
#include <cstdlib>

#include "Game.h"

enum class VisualEntity {
  kPlayer,
  kEnemy,
  kAlly,
  kWall,
  kFactory,
  kStatus,
  kRoughTerrain,
  kFreeCell,
  kUnexplored,
  kFogWall,
  kFogFactory,
  kFogOther
};

struct CellAppearance {
  char symbol = '.';
  std::string normal_color = "\033[0m";
  std::string highlight_color = "\033[0m";
};

class DefaultVisualConfig {
 public:
  DefaultVisualConfig() = default;

  CellAppearance GetAppearance(VisualEntity entity) const;
  bool HadConfigWarning() const { return false; }
  std::string GetConfigStatusMessage() const { return ""; }
};

class FileVisualConfig {
 public:
  explicit FileVisualConfig(const std::string& filename = "visual.txt");

  bool LoadConfig(const std::string& filename);
  CellAppearance GetAppearance(VisualEntity entity) const;
  bool HadConfigWarning() const { return had_warning_; }
  const std::string& GetConfigStatusMessage() const { return status_message_; }

 private:
  void SetDefaults();
  void WriteDefaultFile(const std::string& filename) const;

  std::unordered_map<VisualEntity, CellAppearance> styles_;
  bool had_warning_ = false;
  std::string status_message_;
};

template <typename VisualConfig = DefaultVisualConfig>
class Visual {
 public:
  explicit Visual(VisualConfig config = VisualConfig())
      : config_(std::move(config)) {}

  const VisualConfig& GetConfig() const { return config_; }

  void Render(const Game& game, const std::string& status_message,
              bool highlight_mode = false, int level_number = 1,
              const std::string& mode_name = "",
              const std::string& controls_hint = "") const {

    std::system("cls");

    const Map& map = game.GetMap();
    auto player = game.GetPlayer();

    std::string mode_str = highlight_mode ? "ON" : "OFF";
    std::string diff_str = DifficultyToString(game.GetDifficulty());
    if (!mode_name.empty()) {
      std::cout << std::format("Mode: {} | Difficulty: {} | Level: {} | Move {} | Highlight: {}\n",
                               mode_name, diff_str, level_number, game.GetMoveCount(), mode_str);
    } else {
      std::cout << std::format("Difficulty: {} | Level: {} | Move {} | Highlight: {}\n",
                               diff_str, level_number, game.GetMoveCount(), mode_str);
    }

    const auto& modifiers = game.GetModifiers();
    if (!modifiers.empty()) {
      std::cout << "Modifiers: ";
      for (size_t i = 0; i < modifiers.size(); ++i) {
        std::cout << ModifierToString(modifiers[i]) << (i + 1 < modifiers.size() ? " | " : "");
      }
      std::cout << "\n";
    }

    if (player) {
      std::string shield_str = "";
      int shield_points = player->GetTotalShield();
      if (shield_points > 0) shield_str = std::format(" [+{} Shield]", shield_points);

      std::cout << std::format(
          "Player [Rank: {} | Health: {}/{}{} | Energy: {}/{} | Exp: {}/{} | Speed: {} | Enemies: {}]\n",
          player->GetRank(), player->GetHealth(), player->GetMaxHealth(), shield_str,
          player->GetEnergy(), player->GetMaxEnergy(),
          player->GetCurrentExperience(), player->GetExperienceToRankUp(),
          player->GetSpeed(), game.GetEnemies().size());

      std::cout << "Abilities:\n";
      const auto& abilities = player->GetAbilities();
      if (abilities.empty()) {
        std::cout << "  (None)\n";
      } else {
        for (size_t i = 0; i < abilities.size(); ++i) {
          std::cout << std::format("  [{}] {} Lv.{} (Cost: {} E)\n",
                                   i + 1, abilities[i]->GetName(), abilities[i]->GetLevel(),
                                   abilities[i]->GetEnergyCost());
        }
      }
      std::cout << "\n";
      std::cout << "Inventory:\n";
      const auto& inventory = player->GetInventory();
      if (inventory.empty()) {
        std::cout << "  (Empty)\n";
      } else {
        for (size_t i = 0; i < inventory.size(); ++i) {
          std::cout << std::format("  [{}] {}\n", i + 1, inventory[i]->GetName());
        }
      }
      std::cout << "\n";
    }

    const std::string kResetColor = "\033[0m";

    for (int y = 0; y < map.GetHeight(); ++y) {
      for (int x = 0; x < map.GetWidth(); ++x) {
        const Cell* cell = map.GetCell(x, y);
        VisualEntity entity = ResolveCellEntity(cell);
        CellAppearance appearance = config_.GetAppearance(entity);

        const std::string& color =
            highlight_mode ? appearance.highlight_color : appearance.normal_color;

        std::cout << color << appearance.symbol << ' ' << kResetColor;
      }
      std::cout << "\n";
    }

    if (!status_message.empty()) {
      std::cout << "\n[LOG]: " << status_message << "\n";
    }

    if (!controls_hint.empty()) {
      std::cout << "\n" << controls_hint << "\n";
    }
    std::cout << "Enter command: ";
  }

 private:
  static VisualEntity ResolveCellEntity(const Cell* cell) {
    if (!cell || !cell->IsDiscovered()) {
      return VisualEntity::kUnexplored;
    }
    if (!cell->IsVisible()) {
      if (cell->GetCellType() == CellType::kWall) return VisualEntity::kFogWall;
      if (cell->GetCellType() == CellType::kFactory) return VisualEntity::kFogFactory;
      return VisualEntity::kFogOther;
    }
    if (cell->IsOccupied()) {
      auto occupant = cell->GetOccupant();
      if (occupant->GetTeam() == Team::kPlayer) return VisualEntity::kPlayer;
      if (occupant->GetTeam() == Team::kEnemy) return VisualEntity::kEnemy;
      return VisualEntity::kAlly;
    }
    if (cell->GetCellType() == CellType::kWall) return VisualEntity::kWall;
    if (cell->GetCellType() == CellType::kFactory) return VisualEntity::kFactory;
    if (cell->HasStatuses()) return VisualEntity::kStatus;
    if (cell->GetMoveCost() > 1) return VisualEntity::kRoughTerrain;
    return VisualEntity::kFreeCell;
  }

  VisualConfig config_;
};