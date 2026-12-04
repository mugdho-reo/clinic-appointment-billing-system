#include "clinic/core/Logger.hpp"

namespace clinic::core {

Logger& Logger::instance() {
  static Logger instance;
  return instance;
}

void Logger::setLevel(LogLevel) {}
LogLevel Logger::level() const {
  return level_;
}
void Logger::log(LogLevel, const std::string&) {}
void Logger::debug(const std::string&) {}
void Logger::info(const std::string&) {}
void Logger::warn(const std::string&) {}
void Logger::error(const std::string&) {}
std::vector<std::string> Logger::entries() const {
  return {};
}
void Logger::clear() {}

}  // namespace clinic::core
