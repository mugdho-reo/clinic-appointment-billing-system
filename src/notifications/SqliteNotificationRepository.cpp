#include "clinic/notifications/SqliteNotificationRepository.hpp"

#include <sqlite3.h>

#include <string>

namespace clinic::notifications {

namespace {
std::string colText(sqlite3_stmt* stmt, int col) {
  const unsigned char* text = sqlite3_column_text(stmt, col);
  return text ? reinterpret_cast<const char*>(text) : "";
}

NotificationLog mapRow(sqlite3_stmt* stmt) {
  NotificationLog log;
  log.id = sqlite3_column_int(stmt, 0);
  log.channel = colText(stmt, 1);
  log.recipient = colText(stmt, 2);
  log.subject = colText(stmt, 3);
  log.message = colText(stmt, 4);
  log.status = colText(stmt, 5);
  log.sentAt = colText(stmt, 6);
  return log;
}
}  // namespace

SqliteNotificationRepository::SqliteNotificationRepository(core::Database& db) : db_(db) {
  db_.execute(R"sql(
    CREATE TABLE IF NOT EXISTS notifications (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      channel TEXT NOT NULL,
      recipient TEXT NOT NULL,
      subject TEXT NOT NULL,
      message TEXT NOT NULL,
      status TEXT NOT NULL,
      sent_at TEXT NOT NULL
    );
  )sql");
}

NotificationLog SqliteNotificationRepository::create(const NotificationLog& entity) {
  db_.executeParams(
      "INSERT INTO notifications (channel, recipient, subject, message, status, sent_at) "
      "VALUES (?, ?, ?, ?, ?, ?);",
      {entity.channel, entity.recipient, entity.subject, entity.message, entity.status,
       entity.sentAt});
  NotificationLog created = entity;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::optional<NotificationLog> SqliteNotificationRepository::findById(int id) const {
  std::optional<NotificationLog> result;
  db_.query(
      "SELECT id, channel, recipient, subject, message, status, sent_at "
      "FROM notifications WHERE id = ?;",
      {std::to_string(id)}, [&](sqlite3_stmt* stmt) { result = mapRow(stmt); });
  return result;
}

std::vector<NotificationLog> SqliteNotificationRepository::findAll() const {
  std::vector<NotificationLog> list;
  db_.query(
      "SELECT id, channel, recipient, subject, message, status, sent_at "
      "FROM notifications ORDER BY id;",
      {}, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

bool SqliteNotificationRepository::update(const NotificationLog& entity) {
  db_.executeParams(
      "UPDATE notifications SET channel = ?, recipient = ?, subject = ?, message = ?, "
      "status = ?, sent_at = ? WHERE id = ?;",
      {entity.channel, entity.recipient, entity.subject, entity.message, entity.status,
       entity.sentAt, std::to_string(entity.id)});
  return db_.changes() > 0;
}

bool SqliteNotificationRepository::remove(int id) {
  db_.executeParams("DELETE FROM notifications WHERE id = ?;", {std::to_string(id)});
  return db_.changes() > 0;
}

std::vector<NotificationLog> SqliteNotificationRepository::findByRecipient(
    const std::string& recipient) const {
  std::vector<NotificationLog> list;
  db_.query(
      "SELECT id, channel, recipient, subject, message, status, sent_at "
      "FROM notifications WHERE recipient = ? ORDER BY id;",
      {recipient}, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

}  // namespace clinic::notifications
