#include "clinic/core/Logger.hpp"

namespace clinic::core {

namespace {
const char* levelLabel(LogLevel level) {
  switch (level) {
    case LogLevel::Debug:
      return "DEBUG";
    case LogLevel::Info:
      return "INFO";
    case LogLevel::Warn:
      return "WARN";
    case LogLevel::Error:
      return "ERROR";
  }
  return "INFO";
}
}  // namespace

Logger& Logger::instance() {
  static Logger instance;
  return instance;
}

void Logger::setLevel(LogLevel level) {
  std::lock_guard<std::mutex> lock(mutex_);
  level_ = level;
}

LogLevel Logger::level() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return level_;
}

void Logger::log(LogLevel level, const std::string& message) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (static_cast<int>(level) < static_cast<int>(level_)) {
    return;
  }
  entries_.push_back(std::string("[") + levelLabel(level) + "] " + message);
}

void Logger::debug(const std::string& message) {
  log(LogLevel::Debug, message);
}
void Logger::info(const std::string& message) {
  log(LogLevel::Info, message);
}
void Logger::warn(const std::string& message) {
  log(LogLevel::Warn, message);
}
void Logger::error(const std::string& message) {
  log(LogLevel::Error, message);
}

std::vector<std::string> Logger::entries() const {
  std::lock_guard<std::mutex> lock(mutex_);
  return entries_;
}

void Logger::clear() {
  std::lock_guard<std::mutex> lock(mutex_);
  entries_.clear();
}

}  // namespace clinic::core
