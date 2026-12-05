#pragma once
#include <chrono>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <functional>
#include <iomanip>
#include <sstream>
#include <string>

enum class LogLevel : uint8_t {
  kNone         = 0,
  kProgramInfo  = 1 << 0, 
  kGameInfo     = 1 << 1,
  kProgramError = 1 << 2,  
  kGameError    = 1 << 3, 
  kAll          = kProgramInfo | kGameInfo | kProgramError | kGameError
};

inline LogLevel operator|(LogLevel a, LogLevel b) {
  return static_cast<LogLevel>(static_cast<uint8_t>(a) | static_cast<uint8_t>(b));
}

inline LogLevel operator&(LogLevel a, LogLevel b) {
  return static_cast<LogLevel>(static_cast<uint8_t>(a) & static_cast<uint8_t>(b));
}

inline LogLevel& operator|=(LogLevel& a, LogLevel b) {
  a = a | b;
  return a;
}

enum class LogMode {
  kSingleFile,  
  kSplitFiles 
};

template <LogMode Mode>
class Logger {
 public:
  static void Configure(LogLevel enabled_levels,
                        const std::string& primary_file = "game.log",
                        const std::string& error_file = "game_errors.log") {
    enabled_levels_ = enabled_levels;
    primary_filename_ = primary_file;
    error_filename_ = error_file;
    if (primary_stream_.is_open()) primary_stream_.close();
    if (error_stream_.is_open()) error_stream_.close();
  }

  static void Log(LogLevel level, const std::string& message) {
    if (level == LogLevel::kNone || (enabled_levels_ & level) == LogLevel::kNone) {
      return;
    }
    std::string formatted = " [" + LevelToString(level) + "] " + message;
    WriteToFile(level, formatted);
  }

 private:
  static void WriteToFile(LogLevel level, const std::string& line) {
    if constexpr (Mode == LogMode::kSingleFile) {
      if (!primary_stream_.is_open()) {
        primary_stream_.open(primary_filename_, std::ios::app);
      }
      if (primary_stream_.is_open()) {
        primary_stream_ << line << "\n";
        primary_stream_.flush();
      }
    } else {
      bool is_error = (level == LogLevel::kProgramError || level == LogLevel::kGameError);
      if (is_error) {
        if (!error_stream_.is_open()) {
          error_stream_.open(error_filename_, std::ios::app);
        }
        if (error_stream_.is_open()) {
          error_stream_ << line << "\n";
          error_stream_.flush();
        }
      } else {
        if (!primary_stream_.is_open()) {
          primary_stream_.open(primary_filename_, std::ios::app);
        }
        if (primary_stream_.is_open()) {
          primary_stream_ << line << "\n";
          primary_stream_.flush();
        }
      }
    }
  }

  static std::string LevelToString(LogLevel level) {
    switch (level) {
      case LogLevel::kProgramInfo:  return "PROGRAM_INFO";
      case LogLevel::kGameInfo:     return "GAME_INFO";
      case LogLevel::kProgramError: return "PROGRAM_ERROR";
      case LogLevel::kGameError:    return "GAME_ERROR";
      default:                      return "NONE";
    }
  }


  static inline LogLevel enabled_levels_ = LogLevel::kNone;
  static inline std::string primary_filename_ = "game.log";
  static inline std::string error_filename_ = "game_errors.log";
  static inline std::ofstream primary_stream_;
  static inline std::ofstream error_stream_;
};

class GameLogger {
 public:
  template <LogMode Mode>
  static void Init(LogLevel enabled_levels,
                   const std::string& primary_file = "game.log",
                   const std::string& error_file = "game_errors.log") {
    Logger<Mode>::Configure(enabled_levels, primary_file, error_file);
    sink_ = [](LogLevel lvl, const std::string& msg) {
      Logger<Mode>::Log(lvl, msg);
    };
  }

  static void Log(LogLevel level, const std::string& message) {
    if (sink_) {
      sink_(level, message);
    }
  }

 private:
  static inline std::function<void(LogLevel, const std::string&)> sink_;
};