#pragma once

#include <memory>
#include <string>

#include "clinic/notifications/Notification.hpp"

namespace clinic::notifications {

class EmailNotificationSender : public INotificationSender {
 public:
  std::string channel() const override { return "email"; }
  bool send(const std::string& recipient, const std::string& subject,
            const std::string& message) override;
};

class SmsNotificationSender : public INotificationSender {
 public:
  std::string channel() const override { return "sms"; }
  bool send(const std::string& recipient, const std::string& subject,
            const std::string& message) override;
};

class ConsoleNotificationSender : public INotificationSender {
 public:
  std::string channel() const override { return "console"; }
  bool send(const std::string& recipient, const std::string& subject,
            const std::string& message) override;
};

/**
 * @brief Factory Method creating concrete INotificationSender instances by channel.
 */
class NotificationFactory {
 public:
  static std::unique_ptr<INotificationSender> create(const std::string& channel);
};

}  // namespace clinic::notifications
