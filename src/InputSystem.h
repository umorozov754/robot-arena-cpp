#pragma once
#include <string>
#include <unordered_map>

enum class GameCommand {
  kMoveUp,
  kMoveDown,
  kMoveLeft,
  kMoveRight,
  kAbility1,
  kAbility2,
  kAbility3,
  kAbility4,
  kUseItem,
  kEndTurn,
  kToggleHighlight,
  kSaveGame,
  kLoadGame,
  kMainMenu,
  kUnknown
};

class InputSystem {
 public:
  explicit InputSystem(const std::string& config_filename = "controls.txt");

  bool LoadConfig(const std::string& filename);
  void SetDefaultControls();

  bool HadConfigWarning() const;
  const std::string& GetConfigStatusMessage() const;

  GameCommand ReadCommand() const;
  char GetKeyForCommand(GameCommand cmd) const;
  std::string BuildControlsHint() const;

  bool ReadInt(int& out_value) const;
  bool ReadTargetCoordinates(int& out_x, int& out_y) const;
  std::string ReadLineOrDefault(const std::string& default_value) const;
  void WaitForEnter() const;

 private:
  void WriteDefaultConfigFile(const std::string& filename) const;

  std::unordered_map<char, GameCommand> key_to_command_;
  std::unordered_map<GameCommand, char> command_to_key_;
  bool had_warning_;
  std::string config_status_message_;
};