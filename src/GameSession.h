#pragma once
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "Abilities.h"
#include "Difficulty.h"
#include "Game.h"
#include "InputSystem.h"
#include "Logger.h"
#include "SaveManager.h"
#include "Visual.h"

enum class SessionResult {
  kReturnedToMenu,
  kSwitchSessionWithLoadedData
};

template <typename LevelStrategy, typename VisualConfig = DefaultVisualConfig>
class GameSession {
 public:
  explicit GameSession(const InputSystem& input,
                       LevelStrategy strategy = LevelStrategy(),
                       VisualConfig visual_config = VisualConfig())
      : input_(input),
        strategy_(std::move(strategy)),
        visual_(std::move(visual_config)),
        game_(20, 20),
        current_level_(1) {}

  SessionResult StartNewGame(std::optional<SaveData>& pending_load,
                             GameDifficulty difficulty = GameDifficulty::kNormal) {
    current_level_ = 1;
    game_.SetDifficultyConfig(difficulty, RollRandomModifiers(difficulty));

    std::shared_ptr<Robot> player = nullptr;
    if (!strategy_.SetupLevel(game_, player, current_level_)) {
      GameLogger::Log(LogLevel::kProgramError, "Failed to initialize level 1.");
      std::cout << "Failed to initialize level 1.\n";
      return SessionResult::kReturnedToMenu;
    }

    ChooseInitialAbility(game_.GetPlayer(), game_.GetMap());
    return RunSessionLoop(pending_load, BuildInitialLog());
  }

  SessionResult StartFromValidatedSave(const SaveData& data,
                                       std::optional<SaveData>& pending_load) {
    current_level_ = data.level;
    SaveManager::ApplySaveData(data, game_);
    return RunSessionLoop(pending_load, BuildInitialLog());
  }

 private:
  std::string BuildInitialLog() const {
    std::string log;
    if (input_.HadConfigWarning()) log += input_.GetConfigStatusMessage();
    if (visual_.GetConfig().HadConfigWarning()) {
      if (!log.empty()) log += " | ";
      log += visual_.GetConfig().GetConfigStatusMessage();
    }
    return log;
  }

  SessionResult RunSessionLoop(std::optional<SaveData>& pending_load,
                               const std::string& initial_message = "") {
    std::string status_message = initial_message;
    bool highlight_mode = false;
    const std::string controls_hint = input_.BuildControlsHint();

    while (true) {
      while (game_.GetState() == GameState::kInProgress) {
        if (game_.GetPlayer() && game_.GetPlayer()->GetPendingRankUps() > 0) {
          visual_.Render(game_, status_message, highlight_mode, current_level_,
                         strategy_.GetModeName(), controls_hint);
          status_message.clear();
          ProcessPlayerRankUp(game_.GetPlayer(), game_.GetMap());
        }

        visual_.Render(game_, status_message, highlight_mode, current_level_,
                       strategy_.GetModeName(), controls_hint);
        status_message.clear();

        GameCommand cmd = input_.ReadCommand();

        if (cmd == GameCommand::kMainMenu) {
          GameLogger::Log(LogLevel::kProgramInfo,
                          "User returned to main menu from level " +
                          std::to_string(current_level_) + ".");
          return SessionResult::kReturnedToMenu;
        }

        if (cmd == GameCommand::kSaveGame) {
          std::cout << "Save file name [savegame.txt]: ";
          std::string filename = input_.ReadLineOrDefault("savegame.txt");
          GameLogger::Log(LogLevel::kProgramInfo,
                          "Attempting to save game to '" + filename + "'.");
          if (SaveManager::SaveGame(filename, game_, LevelStrategy::GetKind(), current_level_)) {
            status_message = "Game saved to '" + filename + "'.";
            GameLogger::Log(LogLevel::kProgramInfo, status_message);
          } else {
            status_message = "Failed to save game to '" + filename + "'.";
            GameLogger::Log(LogLevel::kProgramError, status_message);
          }
          continue;
        }

        if (cmd == GameCommand::kLoadGame) {
          std::cout << "Load file name [savegame.txt]: ";
          std::string filename = input_.ReadLineOrDefault("savegame.txt");
          GameLogger::Log(LogLevel::kProgramInfo,
                          "Attempting to load game from '" + filename + "'.");
          SaveData loaded_data;
          std::string error_msg;

          if (!SaveManager::LoadAndValidate(filename, loaded_data, error_msg)) {
            status_message = "Load failed (" + error_msg + "). Current game state preserved.";
            GameLogger::Log(LogLevel::kProgramError,
                            "In-game load failed for '" + filename + "': " + error_msg);
            continue;
          }

          if (loaded_data.kind == LevelStrategy::GetKind()) {
            if (!strategy_.HasLevel(loaded_data.level)) {
              status_message = "Load failed (Level " + std::to_string(loaded_data.level) +
                               " is out of bounds for this mode). Current game state preserved.";
              GameLogger::Log(LogLevel::kProgramError,
                              "In-game load failed for '" + filename + "': level out of bounds.");
              continue;
            }
            current_level_ = loaded_data.level;
            SaveManager::ApplySaveData(loaded_data, game_);
            status_message = "Game loaded successfully from '" + filename + "'.";
            GameLogger::Log(LogLevel::kProgramInfo, status_message);
          } else {
            GameLogger::Log(LogLevel::kProgramInfo,
                            "Game loaded from '" + filename + "' (switching strategy session).");
            pending_load = std::move(loaded_data);
            return SessionResult::kSwitchSessionWithLoadedData;
          }
          continue;
        }

        if (cmd == GameCommand::kEndTurn) {
          GameLogger::Log(LogLevel::kGameInfo, "Player ended turn manually.");
          game_.EndMove();
          continue;
        }

        if (cmd == GameCommand::kToggleHighlight) {
          highlight_mode = !highlight_mode;
          status_message = highlight_mode ? "Highlight mode activated." : "Highlight mode deactivated.";
          continue;
        }

        if (cmd == GameCommand::kUseItem) {
          const auto& inv = game_.GetPlayer()->GetInventory();
          if (inv.empty()) {
            status_message = "Your inventory is empty!";
            GameLogger::Log(LogLevel::kGameError,
                            "Player attempted to use item with empty inventory.");
            continue;
          }

          std::cout << "Enter item number to use (or 0 to cancel): ";
          int item_idx = 0;
          if (input_.ReadInt(item_idx)) {
            if (item_idx > 0 && item_idx <= static_cast<int>(inv.size())) {
              std::string item_name = inv[item_idx - 1]->GetName();
              game_.GetPlayer()->UseItem(item_idx - 1);
              status_message = "Used item: " + item_name;
              GameLogger::Log(LogLevel::kGameInfo, "Player used item '" + item_name + "'.");
            } else if (item_idx != 0) {
              status_message = "Invalid item number.";
              GameLogger::Log(LogLevel::kGameError, "Player selected invalid item number.");
            }
          } else {
            status_message = "Invalid input.";
            GameLogger::Log(LogLevel::kGameError, "Invalid input while selecting item.");
          }
          continue;
        }

        if (cmd == GameCommand::kAbility1 || cmd == GameCommand::kAbility2 ||
            cmd == GameCommand::kAbility3 || cmd == GameCommand::kAbility4) {
          if (game_.HasModifier(GameModifier::kOneAbilityPerTurn) &&
              game_.WasAbilityUsedThisTurn()) {
            status_message = "Modifier active: You can only use 1 ability per turn!";
            GameLogger::Log(LogLevel::kGameError,
                            "Player tried to use a second ability in one turn (blocked by modifier).");
            continue;
          }

          size_t ability_idx = 0;
          if (cmd == GameCommand::kAbility2) ability_idx = 1;
          else if (cmd == GameCommand::kAbility3) ability_idx = 2;
          else if (cmd == GameCommand::kAbility4) ability_idx = 3;

          const auto& abilities = game_.GetPlayer()->GetAbilities();
          if (ability_idx < abilities.size()) {
            int tx = 0, ty = 0;

            if (abilities[ability_idx]->RequiresTarget()) {
              std::cout << "Target rel_X rel_Y: ";
              input_.ReadTargetCoordinates(tx, ty);
            }

            bool success = game_.UsePlayerAbility(ability_idx, tx, ty);
            if (!success) {
              status_message = "Cannot use ability (not enough energy or invalid target)!";
            } else {
              status_message = "Ability used successfully.";
            }
          } else {
            status_message = "Invalid ability index!";
            GameLogger::Log(LogLevel::kGameError,
                            "Player selected non-existent ability slot #" +
                            std::to_string(ability_idx + 1) + ".");
          }
          continue;
        }

        if (cmd == GameCommand::kMoveUp || cmd == GameCommand::kMoveDown ||
            cmd == GameCommand::kMoveLeft || cmd == GameCommand::kMoveRight) {
          Direction direction = Direction::kUp;
          if (cmd == GameCommand::kMoveDown) direction = Direction::kDown;
          else if (cmd == GameCommand::kMoveLeft) direction = Direction::kLeft;
          else if (cmd == GameCommand::kMoveRight) direction = Direction::kRight;

          if (game_.GetPlayer()->GetMovePoints() <= 0) {
            status_message = "No move points left this turn! End your turn.";
            GameLogger::Log(LogLevel::kGameError, "Player tried to move with 0 move points.");
          } else if (game_.GetPlayer()->GetEnergy() < 6) {
            status_message = "Not enough energy to move (requires 6 E)! End your turn.";
            GameLogger::Log(LogLevel::kGameError,
                            "Player tried to move with insufficient energy (< 6 E).");
          } else {
            std::string move_message;
            bool moved = game_.PlayerMove(direction, move_message);
            if (!moved) {
              status_message = "Cannot move there!";
            } else if (!move_message.empty()) {
              status_message = move_message;
            } else {
              status_message = "Moved successfully.";
            }
          }
          continue;
        }

        status_message = "Unknown command!";
        GameLogger::Log(LogLevel::kGameError, "Player entered unknown command key.");
      }

      if (game_.GetState() == GameState::kPlayerLost) {
        GameLogger::Log(LogLevel::kProgramInfo,
                        "Game over: player lost at level " + std::to_string(current_level_) + ".");
        visual_.Render(game_, status_message, highlight_mode, current_level_,
                       strategy_.GetModeName(), controls_hint);
        std::cout << "\nYou lose! Reached level " << current_level_ << ".\n";
        std::cout << "Press Enter to return to main menu...";
        input_.WaitForEnter();
        return SessionResult::kReturnedToMenu;
      }

      if (game_.GetState() == GameState::kPlayerWon) {
        ProcessPlayerRankUp(game_.GetPlayer(), game_.GetMap());

        if (strategy_.HasLevel(current_level_ + 1)) {
          ++current_level_;
          auto player = game_.GetPlayer();
          bool clear_statuses = !game_.HasModifier(GameModifier::kKeepStatusesBetweenLevels);
          player->PrepareForNextLevel(clear_statuses);

          if (!strategy_.SetupLevel(game_, player, current_level_)) {
            GameLogger::Log(LogLevel::kProgramError,
                            "Error setting up level " + std::to_string(current_level_) + ".");
            std::cout << "\nError setting up level " << current_level_ << ".\n";
            std::cout << "Press Enter to return to main menu...";
            input_.WaitForEnter();
            return SessionResult::kReturnedToMenu;
          }
          GameLogger::Log(LogLevel::kGameInfo,
                          "Player cleared level and transitioned to Level " +
                          std::to_string(current_level_) + ".");
          status_message = clear_statuses
              ? "Level cleared! Welcome to Level " + std::to_string(current_level_) +
                ". Energy restored, statuses cleared."
              : "Level cleared! Welcome to Level " + std::to_string(current_level_) +
                ". Energy restored (statuses persisted due to modifier).";
        } else {
          GameLogger::Log(LogLevel::kProgramInfo,
                          "Game completed: player won at level " +
                          std::to_string(current_level_) + ".");
          visual_.Render(game_, status_message, highlight_mode, current_level_,
                         strategy_.GetModeName(), controls_hint);
          std::cout << "\nCongratulations! You won the game!\n";
          std::cout << "Press Enter to return to main menu...";
          input_.WaitForEnter();
          return SessionResult::kReturnedToMenu;
        }
      }
    }
  }

  void ChooseInitialAbility(std::shared_ptr<Robot> player, Map& map) {
    if (!player) return;

    int choice = 0;
    while (true) {
      std::cout << "Choose initial ability:\n";
      std::cout << "1. AoE Attack\n";
      std::cout << "2. Ranged Attack\n";
      std::cout << "3. Heal\n";
      std::cout << "4. Teleport\n";
      std::cout << "Enter (1-4): ";

      if (input_.ReadInt(choice) && choice >= 1 && choice <= 4) {
        break;
      }
      std::cout << "Invalid input. Please enter a number between 1 and 4.\n\n";
    }

    switch (choice) {
      case 1:
        player->AddAbility(std::make_unique<AoEAttackAbility>(*player, map));
        GameLogger::Log(LogLevel::kGameInfo, "Player chose initial ability: AoE Attack.");
        break;
      case 2:
        player->AddAbility(std::make_unique<RangedAttackAbility>(*player, map));
        GameLogger::Log(LogLevel::kGameInfo, "Player chose initial ability: Ranged Attack.");
        break;
      case 3:
        player->AddAbility(std::make_unique<HealAbility>(*player));
        GameLogger::Log(LogLevel::kGameInfo, "Player chose initial ability: Heal.");
        break;
      case 4:
        player->AddAbility(std::make_unique<TeleportAbility>(*player, map));
        GameLogger::Log(LogLevel::kGameInfo, "Player chose initial ability: Teleport.");
        break;
    }
  }

  void ProcessPlayerRankUp(std::shared_ptr<Robot> player, Map& map) {
    if (!player || player->GetPendingRankUps() <= 0) return;

    bool upgrades_forbidden = game_.HasModifier(GameModifier::kNoAbilityUpgrades);

    while (player->GetPendingRankUps() > 0) {
      std::cout << "\n=== RANK UP! (Points available: " << player->GetPendingRankUps() << ") ===\n";

      std::vector<std::string> unobtained;
      if (!player->HasAbility("AoE Attack")) unobtained.push_back("AoE Attack");
      if (!player->HasAbility("Ranged Attack")) unobtained.push_back("Ranged Attack");
      if (!player->HasAbility("Heal")) unobtained.push_back("Heal");
      if (!player->HasAbility("Teleport")) unobtained.push_back("Teleport");

      bool can_learn = !unobtained.empty();
      bool can_upgrade = !upgrades_forbidden;

      if (!can_learn && !can_upgrade) {
        std::cout << "Modifier active: Cannot upgrade abilities, and all abilities are already learned.\n";
        GameLogger::Log(LogLevel::kGameInfo,
                        "Player ranked up to Lv." + std::to_string(player->GetRank()) +
                        " (no reward available due to modifier).");
        player->ConsumeRankUp();
        continue;
      }

      int main_choice = 0;
      while (true) {
        std::cout << "Choose reward:\n";
        if (can_upgrade) {
          std::cout << "1. Upgrade existing ability\n";
        } else {
          std::cout << "1. [LOCKED by modifier] Upgrade existing ability\n";
        }
        if (can_learn) {
          std::cout << "2. Learn new ability\n";
        }
        std::cout << "Enter choice: ";

        if (input_.ReadInt(main_choice) &&
            ((main_choice == 1 && can_upgrade) || (main_choice == 2 && can_learn))) {
          break;
        }
        std::cout << "Invalid input or option locked by modifier.\n\n";
      }

      if (main_choice == 2 && can_learn) {
        int sub_choice = 0;
        while (true) {
          std::cout << "Choose ability to learn:\n";
          for (size_t i = 0; i < unobtained.size(); ++i) {
            std::cout << i + 1 << ". " << unobtained[i] << "\n";
          }
          std::cout << "Enter (1-" << unobtained.size() << "): ";

          if (input_.ReadInt(sub_choice) && sub_choice >= 1 &&
              sub_choice <= static_cast<int>(unobtained.size())) {
            break;
          }
          std::cout << "Invalid input.\n\n";
        }

        const std::string& name = unobtained[static_cast<size_t>(sub_choice - 1)];
        if (name == "AoE Attack") player->AddAbility(std::make_unique<AoEAttackAbility>(*player, map));
        else if (name == "Ranged Attack") player->AddAbility(std::make_unique<RangedAttackAbility>(*player, map));
        else if (name == "Heal") player->AddAbility(std::make_unique<HealAbility>(*player));
        else if (name == "Teleport") player->AddAbility(std::make_unique<TeleportAbility>(*player, map));

        GameLogger::Log(LogLevel::kGameInfo,
                        "Player ranked up to Lv." + std::to_string(player->GetRank()) +
                        " and learned ability '" + name + "'.");
        player->ConsumeRankUp();
      } else {
        const auto& abilities = player->GetAbilities();
        int sub_choice = 0;
        while (true) {
          std::cout << "Choose ability to upgrade:\n";
          for (size_t i = 0; i < abilities.size(); ++i) {
            std::cout << i + 1 << ". " << abilities[i]->GetName() << "\n";
          }
          std::cout << "Enter (1-" << abilities.size() << "): ";

          if (input_.ReadInt(sub_choice) && sub_choice >= 1 &&
              sub_choice <= static_cast<int>(abilities.size())) {
            break;
          }
          std::cout << "Invalid input.\n\n";
        }

        size_t idx = static_cast<size_t>(sub_choice - 1);
        std::string upgraded_name = abilities[idx]->GetName();
        player->UpgradeAbility(idx);
        GameLogger::Log(LogLevel::kGameInfo,
                        "Player ranked up to Lv." + std::to_string(player->GetRank()) +
                        " and upgraded ability '" + upgraded_name + "'.");
        player->ConsumeRankUp();
      }
    }
  }

  const InputSystem& input_;
  LevelStrategy strategy_;
  Visual<VisualConfig> visual_;
  Game game_;
  int current_level_;
};