#pragma once

#include <mutex>
#include <string>
#include <unordered_map>

namespace clinic::core {

/**
 * @brief Thread-safe Singleton holding global application configuration.
 */
class Config {
 public:
  static Config& instance();

  Config(const Config&) = delete;
  Config& operator=(const Config&) = delete;

  void set(const std::string& key, const std::string& value);
  std::string get(const std::string& key, const std::string& default_value = "") const;
  int getInt(const std::string& key, int default_value = 0) const;
  bool has(const std::string& key) const;
  void reset();

 private:
  Config() = default;
  mutable std::mutex mutex_;
  std::unordered_map<std::string, std::string> values_;
};

}  // namespace clinic::core
