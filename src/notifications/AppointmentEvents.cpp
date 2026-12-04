#include "clinic/notifications/AppointmentEvents.hpp"

#include <algorithm>

namespace clinic::notifications {

void AppointmentEvents::subscribe(IAppointmentObserver* observer) {
  if (observer == nullptr) {
    return;
  }
  if (std::find(observers_.begin(), observers_.end(), observer) == observers_.end()) {
    observers_.push_back(observer);
  }
}

void AppointmentEvents::unsubscribe(IAppointmentObserver* observer) {
  observers_.erase(std::remove(observers_.begin(), observers_.end(), observer), observers_.end());
}

void AppointmentEvents::notify(const AppointmentEvent& event) const {
  for (IAppointmentObserver* observer : observers_) {
    observer->onAppointmentEvent(event);
  }
}

std::string eventTypeToString(AppointmentEventType type) {
  switch (type) {
    case AppointmentEventType::Booked:
      return "booked";
    case AppointmentEventType::Rescheduled:
      return "rescheduled";
    case AppointmentEventType::Cancelled:
      return "cancelled";
    case AppointmentEventType::Completed:
      return "completed";
  }
  return "unknown";
}

}  // namespace clinic::notifications
