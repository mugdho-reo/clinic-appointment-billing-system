#pragma once

#include <string>
#include <vector>

namespace clinic::notifications {

enum class AppointmentEventType { Booked, Rescheduled, Cancelled, Completed };

struct AppointmentEvent {
  AppointmentEventType type = AppointmentEventType::Booked;
  int appointmentId = 0;
  int patientId = 0;
  int doctorId = 0;
  std::string date;
  std::string startTime;
  std::string recipient;
  std::string details;
};

class IAppointmentObserver {
 public:
  virtual ~IAppointmentObserver() = default;
  virtual void onAppointmentEvent(const AppointmentEvent& event) = 0;
};

/**
 * @brief Observer Subject publishing appointment lifecycle events.
 */
class AppointmentEvents {
 public:
  void subscribe(IAppointmentObserver* observer);
  void unsubscribe(IAppointmentObserver* observer);
  void notify(const AppointmentEvent& event) const;

 private:
  std::vector<IAppointmentObserver*> observers_;
};

std::string eventTypeToString(AppointmentEventType type);

}  // namespace clinic::notifications
