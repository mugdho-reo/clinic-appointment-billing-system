#pragma once

#include <string>

namespace clinic::core {

/**
 * @brief Abstraction over wall-clock time for deterministic unit testing.
 */
class IClock {
 public:
  virtual ~IClock() = default;
  virtual std::string nowIso() const = 0;
  virtual std::string todayDate() const = 0;
  /**
   * @brief Returns day of week (0=Sunday .. 6=Saturday) for a YYYY-MM-DD date.
   */
  virtual int dayOfWeek(const std::string& date) const = 0;
};

class SystemClock : public IClock {
 public:
  std::string nowIso() const override;
  std::string todayDate() const override;
  int dayOfWeek(const std::string& date) const override;
};

}  // namespace clinic::core
