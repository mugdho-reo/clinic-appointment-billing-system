#include "clinic/auth/SqliteUserRepository.hpp"

#include <sqlite3.h>

#include <string>

namespace clinic::auth {

namespace {
std::string colText(sqlite3_stmt* stmt, int col) {
  const unsigned char* text = sqlite3_column_text(stmt, col);
  return text ? reinterpret_cast<const char*>(text) : "";
}

User mapRow(sqlite3_stmt* stmt) {
  User user;
  user.id = sqlite3_column_int(stmt, 0);
  user.username = colText(stmt, 1);
  user.passwordHash = colText(stmt, 2);
  user.role = colText(stmt, 3);
  user.fullName = colText(stmt, 4);
  user.active = sqlite3_column_int(stmt, 5) != 0;
  return user;
}
}  // namespace

SqliteUserRepository::SqliteUserRepository(core::Database& db) : db_(db) {
  db_.execute(R"sql(
    CREATE TABLE IF NOT EXISTS users (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      username TEXT NOT NULL UNIQUE,
      password_hash TEXT NOT NULL,
      role TEXT NOT NULL,
      full_name TEXT NOT NULL,
      active INTEGER NOT NULL DEFAULT 1
    );
  )sql");
}

User SqliteUserRepository::create(const User& entity) {
  db_.executeParams(
      "INSERT INTO users (username, password_hash, role, full_name, active) "
      "VALUES (?, ?, ?, ?, ?);",
      {entity.username, entity.passwordHash, entity.role, entity.fullName,
       entity.active ? "1" : "0"});
  User created = entity;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::optional<User> SqliteUserRepository::findById(int id) const {
  std::optional<User> result;
  db_.query("SELECT id, username, password_hash, role, full_name, active FROM users WHERE id = ?;",
            {std::to_string(id)}, [&](sqlite3_stmt* stmt) { result = mapRow(stmt); });
  return result;
}

std::vector<User> SqliteUserRepository::findAll() const {
  std::vector<User> users;
  db_.query("SELECT id, username, password_hash, role, full_name, active FROM users ORDER BY id;",
            {}, [&](sqlite3_stmt* stmt) { users.push_back(mapRow(stmt)); });
  return users;
}

bool SqliteUserRepository::update(const User& entity) {
  db_.executeParams(
      "UPDATE users SET username = ?, password_hash = ?, role = ?, full_name = ?, active = ? "
      "WHERE id = ?;",
      {entity.username, entity.passwordHash, entity.role, entity.fullName,
       entity.active ? "1" : "0", std::to_string(entity.id)});
  return db_.changes() > 0;
}

bool SqliteUserRepository::remove(int id) {
  db_.executeParams("DELETE FROM users WHERE id = ?;", {std::to_string(id)});
  return db_.changes() > 0;
}

std::optional<User> SqliteUserRepository::findByUsername(const std::string& username) const {
  std::optional<User> result;
  db_.query(
      "SELECT id, username, password_hash, role, full_name, active FROM users WHERE username = ?;",
      {username}, [&](sqlite3_stmt* stmt) { result = mapRow(stmt); });
  return result;
}

}  // namespace clinic::auth
