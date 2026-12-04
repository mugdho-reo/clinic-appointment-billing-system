#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/auth/User.hpp"
#include "clinic/core/Database.hpp"

namespace clinic::auth {

class SqliteUserRepository : public IUserRepository {
 public:
  explicit SqliteUserRepository(core::Database& db);

  User create(const User& entity) override;
  std::optional<User> findById(int id) const override;
  std::vector<User> findAll() const override;
  bool update(const User& entity) override;
  bool remove(int id) override;
  std::optional<User> findByUsername(const std::string& username) const override;

 private:
  core::Database& db_;
};

}  // namespace clinic::auth
