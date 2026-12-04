#include "clinic/notifications/AppointmentEvents.hpp"

namespace clinic::notifications {

void AppointmentEvents::subscribe(IAppointmentObserver*) {}
void AppointmentEvents::unsubscribe(IAppointmentObserver*) {}
void AppointmentEvents::notify(const AppointmentEvent&) const {}
std::string eventTypeToString(AppointmentEventType) {
  return "";
}

}  // namespace clinic::notifications
