#include "clinic/core/IClock.hpp"

namespace clinic::core {

std::string SystemClock::nowIso() const {
  return "";
}
std::string SystemClock::todayDate() const {
  return "";
}
int SystemClock::dayOfWeek(const std::string&) const {
  return -1;
}

}  // namespace clinic::core
