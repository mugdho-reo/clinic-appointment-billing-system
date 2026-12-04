#pragma once

#include <string>
#include <vector>

#include "clinic/core/IRepository.hpp"

namespace clinic::notifications {

struct NotificationLog {
  int id = 0;
  std::string channel;
  std::string recipient;
  std::string subject;
  std::string message;
  std::string status;
  std::string sentAt;
};

class INotificationSender {
 public:
  virtual ~INotificationSender() = default;
  virtual std::string channel() const = 0;
  virtual bool send(const std::string& recipient, const std::string& subject,
                    const std::string& message) = 0;
};

class INotificationRepository : public core::IRepository<NotificationLog> {
 public:
  ~INotificationRepository() override = default;
  virtual std::vector<NotificationLog> findByRecipient(const std::string& recipient) const = 0;
};

}  // namespace clinic::notifications
