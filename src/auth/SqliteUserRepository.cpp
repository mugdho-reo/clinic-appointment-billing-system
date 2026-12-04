#include "clinic/auth/SqliteUserRepository.hpp"

namespace clinic::auth {

SqliteUserRepository::SqliteUserRepository(core::Database& db) : db_(db) {}
User SqliteUserRepository::create(const User&) {
  return {};
}
std::optional<User> SqliteUserRepository::findById(int) const {
  return std::nullopt;
}
std::vector<User> SqliteUserRepository::findAll() const {
  return {};
}
bool SqliteUserRepository::update(const User&) {
  return false;
}
bool SqliteUserRepository::remove(int) {
  return false;
}
std::optional<User> SqliteUserRepository::findByUsername(const std::string&) const {
  return std::nullopt;
}

}  // namespace clinic::auth
