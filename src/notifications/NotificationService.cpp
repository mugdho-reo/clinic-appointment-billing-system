#include "clinic/notifications/NotificationService.hpp"

namespace clinic::notifications {

NotificationService::NotificationService(INotificationRepository& repo, const core::IClock& clock,
                                         SenderFactoryFn sender_factory)
    : repo_(repo), clock_(clock), sender_factory_(std::move(sender_factory)) {}

void NotificationService::onAppointmentEvent(const AppointmentEvent&) {}
NotificationLog NotificationService::sendNotification(const std::string&, const std::string&,
                                                      const std::string&, const std::string&) {
  return {};
}
std::vector<NotificationLog> NotificationService::listLogs(const std::string&) const {
  return {};
}

}  // namespace clinic::notifications
