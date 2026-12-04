#pragma once

#include <mutex>
#include <string>
#include <vector>

namespace clinic::core {

enum class LogLevel { Debug = 0, Info = 1, Warn = 2, Error = 3 };

/**
 * @brief Thread-safe Singleton logger retaining in-memory entries for inspection.
 */
class Logger {
 public:
  static Logger& instance();

  Logger(const Logger&) = delete;
  Logger& operator=(const Logger&) = delete;

  void setLevel(LogLevel level);
  LogLevel level() const;

  void log(LogLevel level, const std::string& message);
  void debug(const std::string& message);
  void info(const std::string& message);
  void warn(const std::string& message);
  void error(const std::string& message);

  std::vector<std::string> entries() const;
  void clear();

 private:
  Logger() = default;
  mutable std::mutex mutex_;
  LogLevel level_ = LogLevel::Info;
  std::vector<std::string> entries_;
};

}  // namespace clinic::core
