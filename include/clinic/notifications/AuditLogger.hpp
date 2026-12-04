#pragma once

#include <string>
#include <vector>

#include "clinic/notifications/AppointmentEvents.hpp"

namespace clinic::notifications {

class AuditLogger : public IAppointmentObserver {
 public:
  void onAppointmentEvent(const AppointmentEvent& event) override;
  std::vector<std::string> history() const;
  void clear();

 private:
  std::vector<std::string> history_;
};

}  // namespace clinic::notifications
