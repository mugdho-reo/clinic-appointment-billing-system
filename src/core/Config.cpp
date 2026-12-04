#include "clinic/core/Config.hpp"

#include <stdexcept>

namespace clinic::core {

Config& Config::instance() {
  static Config instance;
  return instance;
}

void Config::set(const std::string& key, const std::string& value) {
  std::lock_guard<std::mutex> lock(mutex_);
  values_[key] = value;
}

std::string Config::get(const std::string& key, const std::string& default_value) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = values_.find(key);
  return it != values_.end() ? it->second : default_value;
}

int Config::getInt(const std::string& key, int default_value) const {
  std::lock_guard<std::mutex> lock(mutex_);
  auto it = values_.find(key);
  if (it == values_.end()) {
    return default_value;
  }
  try {
    size_t idx = 0;
    int val = std::stoi(it->second, &idx);
    return idx == it->second.size() ? val : default_value;
  } catch (const std::exception&) {
    return default_value;
  }
}

bool Config::has(const std::string& key) const {
  std::lock_guard<std::mutex> lock(mutex_);
  return values_.find(key) != values_.end();
}

void Config::reset() {
  std::lock_guard<std::mutex> lock(mutex_);
  values_.clear();
}

}  // namespace clinic::core
