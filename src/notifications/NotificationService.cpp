#include "clinic/notifications/NotificationService.hpp"

#include <stdexcept>

#include "clinic/notifications/NotificationFactory.hpp"

namespace clinic::notifications {

NotificationService::NotificationService(INotificationRepository& repo, const core::IClock& clock,
                                         SenderFactoryFn sender_factory)
    : repo_(repo), clock_(clock), sender_factory_(std::move(sender_factory)) {
  if (!sender_factory_) {
    sender_factory_ = [](const std::string& ch) { return NotificationFactory::create(ch); };
  }
}

void NotificationService::onAppointmentEvent(const AppointmentEvent& event) {
  const std::string recipient =
      event.recipient.empty() ? ("patient#" + std::to_string(event.patientId)) : event.recipient;
  const std::string action = eventTypeToString(event.type);
  const std::string subject = "Appointment " + action;
  const std::string message = "Appointment #" + std::to_string(event.appointmentId) + " is " +
                              action + " for " + event.date + " at " + event.startTime +
                              (event.details.empty() ? "" : (" (" + event.details + ")"));
  sendNotification("email", recipient, subject, message);
}

NotificationLog NotificationService::sendNotification(const std::string& channel,
                                                      const std::string& recipient,
                                                      const std::string& subject,
                                                      const std::string& message) {
  if (recipient.empty()) {
    throw std::invalid_argument("Notification recipient is required");
  }
  if (message.empty()) {
    throw std::invalid_argument("Notification message is required");
  }

  auto sender = sender_factory_(channel);
  const bool ok = sender->send(recipient, subject, message);

  NotificationLog log;
  log.channel = sender->channel();
  log.recipient = recipient;
  log.subject = subject;
  log.message = message;
  log.status = ok ? "sent" : "failed";
  log.sentAt = clock_.nowIso();
  return repo_.create(log);
}

std::vector<NotificationLog> NotificationService::listLogs(const std::string& recipient) const {
  if (recipient.empty()) {
    return repo_.findAll();
  }
  return repo_.findByRecipient(recipient);
}

}  // namespace clinic::notifications
