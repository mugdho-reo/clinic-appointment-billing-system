#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/Database.hpp"
#include "clinic/notifications/Notification.hpp"

namespace clinic::notifications {

class SqliteNotificationRepository : public INotificationRepository {
 public:
  explicit SqliteNotificationRepository(core::Database& db);

  NotificationLog create(const NotificationLog& entity) override;
  std::optional<NotificationLog> findById(int id) const override;
  std::vector<NotificationLog> findAll() const override;
  bool update(const NotificationLog& entity) override;
  bool remove(int id) override;
  std::vector<NotificationLog> findByRecipient(const std::string& recipient) const override;

 private:
  core::Database& db_;
};

}  // namespace clinic::notifications
