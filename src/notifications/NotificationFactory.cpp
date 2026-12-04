#include "clinic/notifications/NotificationFactory.hpp"

#include <iostream>
#include <stdexcept>

#include "clinic/core/Logger.hpp"

namespace clinic::notifications {

bool EmailNotificationSender::send(const std::string& recipient, const std::string& subject,
                                   const std::string& message) {
  if (recipient.empty()) {
    return false;
  }
  core::Logger::instance().info("EMAIL to=" + recipient + " subject=" + subject +
                                " msg=" + message);
  return true;
}

bool SmsNotificationSender::send(const std::string& recipient, const std::string& subject,
                                 const std::string& message) {
  if (recipient.empty()) {
    return false;
  }
  core::Logger::instance().info("SMS to=" + recipient + " subject=" + subject + " msg=" + message);
  return true;
}

bool ConsoleNotificationSender::send(const std::string& recipient, const std::string& subject,
                                     const std::string& message) {
  std::cout << "[Notification][" << recipient << "] " << subject << ": " << message << "\n";
  core::Logger::instance().info("CONSOLE to=" + recipient + " subject=" + subject);
  return true;
}

std::unique_ptr<INotificationSender> NotificationFactory::create(const std::string& channel) {
  if (channel == "email") {
    return std::make_unique<EmailNotificationSender>();
  }
  if (channel == "sms") {
    return std::make_unique<SmsNotificationSender>();
  }
  if (channel == "console") {
    return std::make_unique<ConsoleNotificationSender>();
  }
  throw std::invalid_argument("Unsupported notification channel: " + channel);
}

}  // namespace clinic::notifications
