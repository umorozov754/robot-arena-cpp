#include "InputSystem.h"
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <utility>
#include <vector>

namespace {

const std::vector<GameCommand>& GetAllRequiredCommands() {
  static const std::vector<GameCommand> kCommands = {
      GameCommand::kMoveUp,
      GameCommand::kMoveDown,
      GameCommand::kMoveLeft,
      GameCommand::kMoveRight,
      GameCommand::kAbility1,
      GameCommand::kAbility2,
      GameCommand::kAbility3,
      GameCommand::kAbility4,
      GameCommand::kUseItem,
      GameCommand::kEndTurn,
      GameCommand::kToggleHighlight,
      GameCommand::kSaveGame,
      GameCommand::kLoadGame,
      GameCommand::kMainMenu
  };
  return kCommands;
}

GameCommand ParseCommandName(const std::string& name) {
  if (name == "MOVE_UP") return GameCommand::kMoveUp;
  if (name == "MOVE_DOWN") return GameCommand::kMoveDown;
  if (name == "MOVE_LEFT") return GameCommand::kMoveLeft;
  if (name == "MOVE_RIGHT") return GameCommand::kMoveRight;
  if (name == "ABILITY_1") return GameCommand::kAbility1;
  if (name == "ABILITY_2") return GameCommand::kAbility2;
  if (name == "ABILITY_3") return GameCommand::kAbility3;
  if (name == "ABILITY_4") return GameCommand::kAbility4;
  if (name == "USE_ITEM") return GameCommand::kUseItem;
  if (name == "END_TURN") return GameCommand::kEndTurn;
  if (name == "TOGGLE_HIGHLIGHT") return GameCommand::kToggleHighlight;
  if (name == "SAVE_GAME") return GameCommand::kSaveGame;
  if (name == "LOAD_GAME") return GameCommand::kLoadGame;
  if (name == "MAIN_MENU") return GameCommand::kMainMenu;
  return GameCommand::kUnknown;
}

std::string CommandToString(GameCommand cmd) {
  switch (cmd) {
    case GameCommand::kMoveUp: return "MOVE_UP";
    case GameCommand::kMoveDown: return "MOVE_DOWN";
    case GameCommand::kMoveLeft: return "MOVE_LEFT";
    case GameCommand::kMoveRight: return "MOVE_RIGHT";
    case GameCommand::kAbility1: return "ABILITY_1";
    case GameCommand::kAbility2: return "ABILITY_2";
    case GameCommand::kAbility3: return "ABILITY_3";
    case GameCommand::kAbility4: return "ABILITY_4";
    case GameCommand::kUseItem: return "USE_ITEM";
    case GameCommand::kEndTurn: return "END_TURN";
    case GameCommand::kToggleHighlight: return "TOGGLE_HIGHLIGHT";
    case GameCommand::kSaveGame: return "SAVE_GAME";
    case GameCommand::kLoadGame: return "LOAD_GAME";
    case GameCommand::kMainMenu: return "MAIN_MENU";
    default: return "UNKNOWN";
  }
}

}

InputSystem::InputSystem(const std::string& config_filename)
    : had_warning_(false) {
  LoadConfig(config_filename);
}

void InputSystem::SetDefaultControls() {
  key_to_command_.clear();
  command_to_key_.clear();

  const std::vector<std::pair<GameCommand, char>> defaults = {
      {GameCommand::kMoveUp, 'w'},
      {GameCommand::kMoveDown, 's'},
      {GameCommand::kMoveLeft, 'a'},
      {GameCommand::kMoveRight, 'd'},
      {GameCommand::kAbility1, '1'},
      {GameCommand::kAbility2, '2'},
      {GameCommand::kAbility3, '3'},
      {GameCommand::kAbility4, '4'},
      {GameCommand::kUseItem, 'u'},
      {GameCommand::kEndTurn, 'e'},
      {GameCommand::kToggleHighlight, 'v'},
      {GameCommand::kSaveGame, 'k'},
      {GameCommand::kLoadGame, 'l'},
      {GameCommand::kMainMenu, 'm'}
  };

  for (const auto& [cmd, key] : defaults) {
    key_to_command_[key] = cmd;
    command_to_key_[cmd] = key;
  }
}

void InputSystem::WriteDefaultConfigFile(const std::string& filename) const {
  std::ofstream out(filename);
  if (!out.is_open()) return;

  out << "# Control configuration: <COMMAND> <SINGLE_KEY>\n";
  for (GameCommand cmd : GetAllRequiredCommands()) {
    auto it = command_to_key_.find(cmd);
    if (it != command_to_key_.end()) {
      out << CommandToString(cmd) << " " << it->second << "\n";
    }
  }
}

bool InputSystem::LoadConfig(const std::string& filename) {
  std::ifstream in(filename);
  if (!in.is_open()) {
    SetDefaultControls();
    WriteDefaultConfigFile(filename);
    had_warning_ = true;
    config_status_message_ =
        "Warning: Controls file '" + filename + "' not found. Created and applied default controls.";
    return false;
  }

  std::unordered_map<char, GameCommand> parsed_key_to_cmd;
  std::unordered_map<GameCommand, char> parsed_cmd_to_key;

  std::string line;
  int line_num = 0;
  while (std::getline(in, line)) {
    ++line_num;
    std::istringstream iss(line);
    std::string cmd_token;
    if (!(iss >> cmd_token)) continue;
    if (cmd_token[0] == '#') continue;

    std::string key_token;
    std::string extra_token;
    if (!(iss >> key_token) || (iss >> extra_token)) {
      SetDefaultControls();
      had_warning_ = true;
      config_status_message_ =
          "Warning: Invalid syntax in '" + filename + "' at line " + std::to_string(line_num) +
          ". Default controls applied.";
      return false;
    }

    GameCommand cmd = ParseCommandName(cmd_token);
    if (cmd == GameCommand::kUnknown) {
      SetDefaultControls();
      had_warning_ = true;
      config_status_message_ =
          "Warning: Unknown command '" + cmd_token + "' in '" + filename +
          "'. Default controls applied.";
      return false;
    }

    if (key_token.size() != 1 || std::isspace(static_cast<unsigned char>(key_token[0]))) {
      SetDefaultControls();
      had_warning_ = true;
      config_status_message_ =
          "Warning: Invalid key '" + key_token + "' for command " + cmd_token +
          ". Default controls applied.";
      return false;
    }

    char key = static_cast<char>(std::tolower(static_cast<unsigned char>(key_token[0])));

    if (parsed_cmd_to_key.count(cmd) > 0) {
      SetDefaultControls();
      had_warning_ = true;
      config_status_message_ =
          "Warning: Multiple keys assigned to command '" + cmd_token +
          "' in '" + filename + "'. Default controls applied.";
      return false;
    }

    if (parsed_key_to_cmd.count(key) > 0) {
      SetDefaultControls();
      had_warning_ = true;
      config_status_message_ =
          std::string("Warning: Key '") + key + "' is assigned to multiple commands in '" +
          filename + "'. Default controls applied.";
      return false;
    }

    parsed_cmd_to_key[cmd] = key;
    parsed_key_to_cmd[key] = cmd;
  }

  const auto& required = GetAllRequiredCommands();
  if (parsed_cmd_to_key.size() != required.size()) {
    SetDefaultControls();
    had_warning_ = true;
    config_status_message_ =
        "Warning: Incomplete controls config in '" + filename +
        "' (not all commands have a key assigned). Default controls applied.";
    return false;
  }

  key_to_command_ = std::move(parsed_key_to_cmd);
  command_to_key_ = std::move(parsed_cmd_to_key);
  had_warning_ = false;
  config_status_message_ = "Controls loaded successfully from '" + filename + "'.";
  return true;
}

bool InputSystem::HadConfigWarning() const { return had_warning_; }

const std::string& InputSystem::GetConfigStatusMessage() const {
  return config_status_message_;
}

GameCommand InputSystem::ReadCommand() const {
  std::string token;
  if (!(std::cin >> token)) {
    return GameCommand::kMainMenu;
  }
  if (token.size() != 1) {
    return GameCommand::kUnknown;
  }
  char key = static_cast<char>(std::tolower(static_cast<unsigned char>(token[0])));
  auto it = key_to_command_.find(key);
  if (it == key_to_command_.end()) {
    return GameCommand::kUnknown;
  }
  return it->second;
}

char InputSystem::GetKeyForCommand(GameCommand cmd) const {
  auto it = command_to_key_.find(cmd);
  return (it != command_to_key_.end()) ? it->second : '?';
}

std::string InputSystem::BuildControlsHint() const {
  auto upper = [this](GameCommand cmd) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(GetKeyForCommand(cmd))));
  };

  std::ostringstream oss;
  oss << "Move: " << upper(GameCommand::kMoveUp) << "/"
      << upper(GameCommand::kMoveLeft) << "/"
      << upper(GameCommand::kMoveDown) << "/"
      << upper(GameCommand::kMoveRight)
      << " | Abilities: " << upper(GameCommand::kAbility1) << ","
      << upper(GameCommand::kAbility2) << ","
      << upper(GameCommand::kAbility3) << ","
      << upper(GameCommand::kAbility4)
      << " | Item: " << upper(GameCommand::kUseItem)
      << " | End Turn: " << upper(GameCommand::kEndTurn)
      << " | Highlight: " << upper(GameCommand::kToggleHighlight)
      << " | Save: " << upper(GameCommand::kSaveGame)
      << " | Load: " << upper(GameCommand::kLoadGame)
      << " | Menu: " << upper(GameCommand::kMainMenu);
  return oss.str();
}

bool InputSystem::ReadInt(int& out_value) const {
  if (std::cin >> out_value) {
    return true;
  }
  std::cin.clear();
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  return false;
}

bool InputSystem::ReadTargetCoordinates(int& out_x, int& out_y) const {
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  std::string coord_line;
  std::getline(std::cin, coord_line);
  if (coord_line.empty()) {
    return false;
  }
  std::stringstream ss(coord_line);
  return static_cast<bool>(ss >> out_x >> out_y);
}

std::string InputSystem::ReadLineOrDefault(const std::string& default_value) const {
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  std::string line;
  std::getline(std::cin, line);
  return line.empty() ? default_value : line;
}

void InputSystem::WaitForEnter() const {
  if (std::cin.peek() == '\n') {
    std::cin.ignore();
  }
  std::cin.get();
}