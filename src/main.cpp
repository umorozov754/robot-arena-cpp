#include <iostream>
#include <optional>
#include <sstream>
#include <string>
#include <utility>

#include "Difficulty.h"
#include "GameSession.h"
#include "InputSystem.h"
#include "LevelStrategies.h"
#include "Logger.h"
#include "SaveManager.h"
#include "Visual.h"

template <typename VisualConfig>
void RunMainLoop(const InputSystem& input, VisualConfig visual_config) {
  constexpr int kRandomCampaignLevels = 3;
  std::optional<SaveData> pending_load;

  while (true) {
    if (!pending_load.has_value()) {
      std::cout << "\n==============================\n";
      std::cout << "         ROBOT ARENA          \n";
      std::cout << "==============================\n";
      std::cout << "1. New Game\n";
      std::cout << "2. Load Game\n";
      std::cout << "3. Exit\n";
      std::cout << "Choose option: ";

      int menu_choice = 0;
      if (!input.ReadInt(menu_choice)) {
        continue;
      }

      if (menu_choice == 3) {
        GameLogger::Log(LogLevel::kProgramInfo, "Application exited by user.");
        std::cout << "Goodbye!\n";
        break;
      }

      if (menu_choice == 1) {
        std::cout << "\nSelect game mode:\n";
        std::cout << "1. Fixed levels (from levels.txt)\n";
        std::cout << "2. Random levels (" << kRandomCampaignLevels << " levels)\n";
        std::cout << "3. Endless mode\n";
        std::cout << "Enter (1-3): ";

        int mode_choice = 0;
        if (!input.ReadInt(mode_choice) || mode_choice < 1 || mode_choice > 3) {
          std::cout << "Invalid mode selection.\n";
          continue;
        }

        std::cout << "\nSelect difficulty:\n";
        std::cout << "1. Easy (Weaker enemies, 0 modifiers)\n";
        std::cout << "2. Normal (Standard enemies, 1 random modifier)\n";
        std::cout << "3. Hard (Stronger enemies, 2 random modifiers)\n";
        std::cout << "Enter (1-3): ";

        int diff_choice = 0;
        if (!input.ReadInt(diff_choice) || diff_choice < 1 || diff_choice > 3) {
          std::cout << "Invalid difficulty selection.\n";
          continue;
        }

        GameDifficulty difficulty = GameDifficulty::kNormal;
        if (diff_choice == 1) difficulty = GameDifficulty::kEasy;
        else if (diff_choice == 3) difficulty = GameDifficulty::kHard;

        GameLogger::Log(LogLevel::kProgramInfo,
                        "Starting new game (Mode: " + std::to_string(mode_choice) +
                        ", Difficulty: " + DifficultyToString(difficulty) + ").");

        if (mode_choice == 1) {
          GameSession<FixedLevelStrategy, VisualConfig> session(
              input, FixedLevelStrategy("levels.txt"), visual_config);
          session.StartNewGame(pending_load, difficulty);
        } else if (mode_choice == 2) {
          GameSession<RandomLevelStrategy<kRandomCampaignLevels>, VisualConfig> session(
              input, {}, visual_config);
          session.StartNewGame(pending_load, difficulty);
        } else {
          GameSession<EndlessLevelStrategy, VisualConfig> session(
              input, {}, visual_config);
          session.StartNewGame(pending_load, difficulty);
        }
      } else if (menu_choice == 2) {
        std::cout << "Load file name [savegame.txt]: ";
        std::string filename = input.ReadLineOrDefault("savegame.txt");

        GameLogger::Log(LogLevel::kProgramInfo,
                        "Attempting to load game from menu: '" + filename + "'.");

        SaveData data;
        std::string error_msg;
        if (!SaveManager::LoadAndValidate(filename, data, error_msg)) {
          GameLogger::Log(LogLevel::kProgramError,
                          "Menu load failed for '" + filename + "': " + error_msg);
          std::cout << "Load failed: " << error_msg << "\n";
          continue;
        }

        GameLogger::Log(LogLevel::kProgramInfo,
                        "Menu load validated successfully for '" + filename + "'.");
        pending_load = std::move(data);
      }
    }

    if (pending_load.has_value()) {
      SaveData data = std::move(*pending_load);
      pending_load.reset();

      if (data.kind == StrategyKind::kFixed) {
        FixedLevelStrategy strategy("levels.txt");
        if (!strategy.HasLevel(data.level)) {
          std::string msg = "Load failed: level " + std::to_string(data.level) +
                            " does not exist in levels.txt.";
          GameLogger::Log(LogLevel::kProgramError, msg);
          std::cout << msg << "\n";
          continue;
        }
        GameSession<FixedLevelStrategy, VisualConfig> session(
            input, std::move(strategy), visual_config);
        session.StartFromValidatedSave(data, pending_load);
      } else if (data.kind == StrategyKind::kRandom) {
        RandomLevelStrategy<kRandomCampaignLevels> strategy;
        if (!strategy.HasLevel(data.level)) {
          std::string msg = "Load failed: level " + std::to_string(data.level) +
                            " exceeds random campaign limit.";
          GameLogger::Log(LogLevel::kProgramError, msg);
          std::cout << msg << "\n";
          continue;
        }
        GameSession<RandomLevelStrategy<kRandomCampaignLevels>, VisualConfig> session(
            input, std::move(strategy), visual_config);
        session.StartFromValidatedSave(data, pending_load);
      } else {
        GameSession<EndlessLevelStrategy, VisualConfig> session(
            input, {}, visual_config);
        session.StartFromValidatedSave(data, pending_load);
      }
    }
  }
}

int main() {
  InputSystem input("controls.txt");

  std::cout << "Select log file mode:\n";
  std::cout << "1. Single file (game.log)\n";
  std::cout << "2. Two files: info (game_info.log) and errors (game_errors.log)\n";
  std::cout << "Enter (1-2) [1]: ";

  int log_file_mode = 1;
  if (!input.ReadInt(log_file_mode) || (log_file_mode != 1 && log_file_mode != 2)) {
    log_file_mode = 1;
  }

  std::cout << "\nSelect logging levels (enter digits separated by space, e.g. '1 3', or '0' to disable):\n";
  std::cout << "0. No logging\n";
  std::cout << "1. Program Info (start, save, load, menu)\n";
  std::cout << "2. Game Info (moves, abilities, rank up, level transitions)\n";
  std::cout << "3. Program Errors (file/config load/save errors)\n";
  std::cout << "4. Game Errors (invalid moves, invalid targets, out of bounds)\n";
  std::cout << "Enter levels: ";

  std::string levels_line = input.ReadLineOrDefault("0");
  std::istringstream iss(levels_line);
  int lvl = 0;
  LogLevel enabled_mask = LogLevel::kNone;

  while (iss >> lvl) {
    if (lvl == 0) {
      enabled_mask = LogLevel::kNone;
      break;
    }
    if (lvl == 1) enabled_mask |= LogLevel::kProgramInfo;
    else if (lvl == 2) enabled_mask |= LogLevel::kGameInfo;
    else if (lvl == 3) enabled_mask |= LogLevel::kProgramError;
    else if (lvl == 4) enabled_mask |= LogLevel::kGameError;
  }

  if (log_file_mode == 2) {
    GameLogger::Init<LogMode::kSplitFiles>(enabled_mask, "game_info.log", "game_errors.log");
  } else {
    GameLogger::Init<LogMode::kSingleFile>(enabled_mask, "game.log");
  }

  GameLogger::Log(LogLevel::kProgramInfo, "Application started.");

  if (input.HadConfigWarning()) {
    std::cout << input.GetConfigStatusMessage() << "\n";
    GameLogger::Log(LogLevel::kProgramError, input.GetConfigStatusMessage());
  } else {
    GameLogger::Log(LogLevel::kProgramInfo, input.GetConfigStatusMessage());
  }

  std::cout << "\nSelect visualization mode:\n";
  std::cout << "1. Standard visualization\n";
  std::cout << "2. File-configurable visualization (visual.txt)\n";
  std::cout << "Enter (1-2) [1]: ";

  int vis_choice = 1;
  if (!input.ReadInt(vis_choice) || (vis_choice != 1 && vis_choice != 2)) {
    vis_choice = 1;
  }

  if (vis_choice == 2) {
    FileVisualConfig file_vis("visual.txt");
    if (file_vis.HadConfigWarning()) {
      std::cout << file_vis.GetConfigStatusMessage() << "\n";
      GameLogger::Log(LogLevel::kProgramError, file_vis.GetConfigStatusMessage());
    } else {
      GameLogger::Log(LogLevel::kProgramInfo, file_vis.GetConfigStatusMessage());
    }
    RunMainLoop<FileVisualConfig>(input, std::move(file_vis));
  } else {
    GameLogger::Log(LogLevel::kProgramInfo, "Standard visualization selected.");
    RunMainLoop<DefaultVisualConfig>(input, DefaultVisualConfig{});
  }

  return 0;
}