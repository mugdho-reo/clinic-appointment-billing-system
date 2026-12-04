#include "clinic/notifications/AuditLogger.hpp"

#include "clinic/core/Logger.hpp"

namespace clinic::notifications {

void AuditLogger::onAppointmentEvent(const AppointmentEvent& event) {
  const std::string entry = "appointment=" + std::to_string(event.appointmentId) +
                            " event=" + eventTypeToString(event.type) +
                            " patient=" + std::to_string(event.patientId) +
                            " doctor=" + std::to_string(event.doctorId) + " date=" + event.date +
                            " time=" + event.startTime;
  history_.push_back(entry);
  core::Logger::instance().info("[AUDIT] " + entry);
}

std::vector<std::string> AuditLogger::history() const {
  return history_;
}

void AuditLogger::clear() {
  history_.clear();
}

}  // namespace clinic::notifications
