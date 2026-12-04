#include "clinic/notifications/NotificationFactory.hpp"

namespace clinic::notifications {

bool EmailNotificationSender::send(const std::string&, const std::string&, const std::string&) {
  return false;
}
bool SmsNotificationSender::send(const std::string&, const std::string&, const std::string&) {
  return false;
}
bool ConsoleNotificationSender::send(const std::string&, const std::string&, const std::string&) {
  return false;
}
std::unique_ptr<INotificationSender> NotificationFactory::create(const std::string&) {
  return nullptr;
}

}  // namespace clinic::notifications
