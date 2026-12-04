#include "clinic/core/Config.hpp"

namespace clinic::core {

Config& Config::instance() {
  static Config instance;
  return instance;
}

void Config::set(const std::string&, const std::string&) {}
std::string Config::get(const std::string&, const std::string&) const {
  return "";
}
int Config::getInt(const std::string&, int) const {
  return -1;
}
bool Config::has(const std::string&) const {
  return false;
}
void Config::reset() {}

}  // namespace clinic::core
