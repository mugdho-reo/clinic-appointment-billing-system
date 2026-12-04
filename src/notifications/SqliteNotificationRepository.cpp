#include "clinic/notifications/SqliteNotificationRepository.hpp"

namespace clinic::notifications {

SqliteNotificationRepository::SqliteNotificationRepository(core::Database& db) : db_(db) {}
NotificationLog SqliteNotificationRepository::create(const NotificationLog&) {
  return {};
}
std::optional<NotificationLog> SqliteNotificationRepository::findById(int) const {
  return std::nullopt;
}
std::vector<NotificationLog> SqliteNotificationRepository::findAll() const {
  return {};
}
bool SqliteNotificationRepository::update(const NotificationLog&) {
  return false;
}
bool SqliteNotificationRepository::remove(int) {
  return false;
}
std::vector<NotificationLog> SqliteNotificationRepository::findByRecipient(
    const std::string&) const {
  return {};
}

}  // namespace clinic::notifications
