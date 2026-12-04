#include "clinic/notifications/AuditLogger.hpp"

namespace clinic::notifications {

void AuditLogger::onAppointmentEvent(const AppointmentEvent&) {}
std::vector<std::string> AuditLogger::history() const {
  return {};
}
void AuditLogger::clear() {}

}  // namespace clinic::notifications
