#include <chrono>
#include <cstdio>
#include <ctime>
#include <stdexcept>

#include "clinic/core/IClock.hpp"

namespace clinic::core {

namespace {
std::tm utcNowTm() {
  const auto now = std::chrono::system_clock::now();
  const std::time_t tt = std::chrono::system_clock::to_time_t(now);
  std::tm utc_tm{};
#if defined(_WIN32)
  gmtime_s(&utc_tm, &tt);
#else
  gmtime_r(&tt, &utc_tm);
#endif
  return utc_tm;
}
}  // namespace

std::string SystemClock::nowIso() const {
  const std::tm utc_tm = utcNowTm();
  char buf[32];
  std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02dZ", utc_tm.tm_year + 1900,
                utc_tm.tm_mon + 1, utc_tm.tm_mday, utc_tm.tm_hour, utc_tm.tm_min, utc_tm.tm_sec);
  return std::string(buf);
}

std::string SystemClock::todayDate() const {
  const std::tm utc_tm = utcNowTm();
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", utc_tm.tm_year + 1900, utc_tm.tm_mon + 1,
                utc_tm.tm_mday);
  return std::string(buf);
}

int SystemClock::dayOfWeek(const std::string& date) const {
  int y = 0;
  int m = 0;
  int d = 0;
  if (date.size() != 10 || std::sscanf(date.c_str(), "%4d-%2d-%2d", &y, &m, &d) != 3 || m < 1 ||
      m > 12 || d < 1 || d > 31) {
    throw std::invalid_argument("Invalid date format, expected YYYY-MM-DD: " + date);
  }
  static constexpr int kMonthOffsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
  if (m < 3) {
    y -= 1;
  }
  return (y + y / 4 - y / 100 + y / 400 + kMonthOffsets[m - 1] + d) % 7;
}

}  // namespace clinic::core
