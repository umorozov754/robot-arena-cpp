#include "Visual.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>
#include <vector>

namespace {

constexpr const char* kColorReset   = "\033[0m";
constexpr const char* kColorRed     = "\033[31m";
constexpr const char* kColorGreen   = "\033[32m";
constexpr const char* kColorYellow  = "\033[33m";
constexpr const char* kColorBlue    = "\033[34m";
constexpr const char* kColorMagenta = "\033[35m";
constexpr const char* kColorCyan    = "\033[36m";
constexpr const char* kColorWhite   = "\033[37m";
constexpr const char* kColorGray    = "\033[90m";

const std::vector<VisualEntity>& GetAllVisualEntities() {
  static const std::vector<VisualEntity> kEntities = {
      VisualEntity::kPlayer,
      VisualEntity::kEnemy,
      VisualEntity::kAlly,
      VisualEntity::kWall,
      VisualEntity::kFactory,
      VisualEntity::kStatus,
      VisualEntity::kRoughTerrain,
      VisualEntity::kFreeCell,
      VisualEntity::kUnexplored,
      VisualEntity::kFogWall,
      VisualEntity::kFogFactory,
      VisualEntity::kFogOther
  };
  return kEntities;
}

std::string EntityToString(VisualEntity entity) {
  switch (entity) {
    case VisualEntity::kPlayer: return "PLAYER";
    case VisualEntity::kEnemy: return "ENEMY";
    case VisualEntity::kAlly: return "ALLY";
    case VisualEntity::kWall: return "WALL";
    case VisualEntity::kFactory: return "FACTORY";
    case VisualEntity::kStatus: return "STATUS";
    case VisualEntity::kRoughTerrain: return "ROUGH";
    case VisualEntity::kFreeCell: return "FREE";
    case VisualEntity::kUnexplored: return "UNEXPLORED";
    case VisualEntity::kFogWall: return "FOG_WALL";
    case VisualEntity::kFogFactory: return "FOG_FACTORY";
    case VisualEntity::kFogOther: return "FOG_OTHER";
  }
  return "UNKNOWN";
}

bool ParseEntityName(const std::string& token, VisualEntity& out_entity) {
  for (VisualEntity e : GetAllVisualEntities()) {
    if (EntityToString(e) == token) {
      out_entity = e;
      return true;
    }
  }
  return false;
}

bool ParseColorName(const std::string& token, std::string& out_ansi, std::string& out_canonical) {
  std::string upper;
  upper.reserve(token.size());
  for (unsigned char ch : token) {
    upper.push_back(static_cast<char>(std::toupper(ch)));
  }

  if (upper == "DEFAULT" || upper == "NONE" || upper == "RESET") {
    out_ansi = kColorReset;
    out_canonical = "DEFAULT";
    return true;
  }
  if (upper == "RED") { out_ansi = kColorRed; out_canonical = "RED"; return true; }
  if (upper == "GREEN") { out_ansi = kColorGreen; out_canonical = "GREEN"; return true; }
  if (upper == "YELLOW") { out_ansi = kColorYellow; out_canonical = "YELLOW"; return true; }
  if (upper == "BLUE") { out_ansi = kColorBlue; out_canonical = "BLUE"; return true; }
  if (upper == "MAGENTA") { out_ansi = kColorMagenta; out_canonical = "MAGENTA"; return true; }
  if (upper == "CYAN") { out_ansi = kColorCyan; out_canonical = "CYAN"; return true; }
  if (upper == "WHITE") { out_ansi = kColorWhite; out_canonical = "WHITE"; return true; }
  if (upper == "GRAY" || upper == "GREY") { out_ansi = kColorGray; out_canonical = "GRAY"; return true; }
  return false;
}

CellAppearance GetStandardAppearance(VisualEntity entity) {
  switch (entity) {
    case VisualEntity::kPlayer:       return {'P', kColorReset, kColorGreen};
    case VisualEntity::kEnemy:        return {'E', kColorReset, kColorRed};
    case VisualEntity::kAlly:         return {'A', kColorReset, kColorCyan};
    case VisualEntity::kWall:         return {'#', kColorReset, kColorBlue};
    case VisualEntity::kFactory:      return {'F', kColorReset, kColorYellow};
    case VisualEntity::kStatus:       return {'S', kColorReset, kColorMagenta};
    case VisualEntity::kRoughTerrain: return {',', kColorReset, kColorReset};
    case VisualEntity::kFreeCell:     return {'.', kColorReset, kColorReset};
    case VisualEntity::kUnexplored:   return {'?', kColorReset, kColorReset};
    case VisualEntity::kFogWall:      return {'#', kColorReset, kColorReset};
    case VisualEntity::kFogFactory:   return {'F', kColorReset, kColorReset};
    case VisualEntity::kFogOther:     return {'?', kColorReset, kColorReset};
  }
  return {'.', kColorReset, kColorReset};
}

}

CellAppearance DefaultVisualConfig::GetAppearance(VisualEntity entity) const {
  return GetStandardAppearance(entity);
}

FileVisualConfig::FileVisualConfig(const std::string& filename) {
  LoadConfig(filename);
}

void FileVisualConfig::SetDefaults() {
  styles_.clear();
  for (VisualEntity entity : GetAllVisualEntities()) {
    styles_[entity] = GetStandardAppearance(entity);
  }
}

void FileVisualConfig::WriteDefaultFile(const std::string& filename) const {
  std::ofstream out(filename);
  if (!out.is_open()) return;

  out << "# Visual configuration: <ENTITY> <SYMBOL> <NORMAL_COLOR> <HIGHLIGHT_COLOR>\n";
  out << "# Available colors: DEFAULT, RED, GREEN, BLUE, YELLOW, MAGENTA, CYAN, WHITE, GRAY\n";
  out << "PLAYER @ CYAN GREEN\n";
  out << "ENEMY X RED RED\n";
  out << "ALLY A BLUE CYAN\n";
  out << "WALL # GRAY BLUE\n";
  out << "FACTORY F YELLOW YELLOW\n";
  out << "STATUS * MAGENTA MAGENTA\n";
  out << "ROUGH ~ YELLOW DEFAULT\n";
  out << "FREE . DEFAULT DEFAULT\n";
  out << "UNEXPLORED ? GRAY GRAY\n";
  out << "FOG_WALL # GRAY GRAY\n";
  out << "FOG_FACTORY F GRAY GRAY\n";
  out << "FOG_OTHER ? GRAY GRAY\n";
}

bool FileVisualConfig::LoadConfig(const std::string& filename) {
  std::ifstream in(filename);
  if (!in.is_open()) {
    WriteDefaultFile(filename);
    in.open(filename);
    if (!in.is_open()) {
      SetDefaults();
      had_warning_ = true;
      status_message_ = "Warning: Could not create '" + filename + "'. Using default visuals.";
      return false;
    }
  }

  std::unordered_map<VisualEntity, CellAppearance> parsed;
  std::string line;
  int line_num = 0;

  while (std::getline(in, line)) {
    ++line_num;
    std::istringstream iss(line);
    std::string entity_tok;
    if (!(iss >> entity_tok)) continue;
    if (entity_tok[0] == '#') continue;

    std::string sym_tok, norm_col_tok, high_col_tok, extra_tok;
    if (!(iss >> sym_tok >> norm_col_tok >> high_col_tok) || (iss >> extra_tok)) {
      SetDefaults();
      had_warning_ = true;
      status_message_ = "Warning: Syntax error in '" + filename + "' at line " +
                        std::to_string(line_num) + ". Using default visuals.";
      return false;
    }

    VisualEntity entity;
    if (!ParseEntityName(entity_tok, entity)) {
      SetDefaults();
      had_warning_ = true;
      status_message_ = "Warning: Unknown entity '" + entity_tok + "' in '" + filename +
                        "'. Using default visuals.";
      return false;
    }

    if (sym_tok.size() != 1 || std::isspace(static_cast<unsigned char>(sym_tok[0]))) {
      SetDefaults();
      had_warning_ = true;
      status_message_ = "Warning: Invalid symbol '" + sym_tok + "' for " + entity_tok +
                        ". Using default visuals.";
      return false;
    }

    std::string norm_ansi, high_ansi, canon;
    if (!ParseColorName(norm_col_tok, norm_ansi, canon) ||
        !ParseColorName(high_col_tok, high_ansi, canon)) {
      SetDefaults();
      had_warning_ = true;
      status_message_ = "Warning: Unknown color in '" + filename + "' at line " +
                        std::to_string(line_num) + ". Using default visuals.";
      return false;
    }

    if (parsed.count(entity) > 0) {
      SetDefaults();
      had_warning_ = true;
      status_message_ = "Warning: Duplicate entity '" + entity_tok + "' in '" + filename +
                        "'. Using default visuals.";
      return false;
    }

    parsed[entity] = CellAppearance{sym_tok[0], norm_ansi, high_ansi};
  }

  if (parsed.size() != GetAllVisualEntities().size()) {
    SetDefaults();
    had_warning_ = true;
    status_message_ = "Warning: Incomplete visual config in '" + filename +
                      "'. Using default visuals.";
    return false;
  }

  styles_ = std::move(parsed);
  had_warning_ = false;
  status_message_ = "Custom visuals loaded from '" + filename + "'.";
  return true;
}

CellAppearance FileVisualConfig::GetAppearance(VisualEntity entity) const {
  auto it = styles_.find(entity);
  if (it != styles_.end()) {
    return it->second;
  }
  return GetStandardAppearance(entity);
}