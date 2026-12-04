#pragma once

#include <optional>
#include <string>

#include "clinic/core/IRepository.hpp"

namespace clinic::auth {

struct User {
  int id = 0;
  std::string username;
  std::string passwordHash;
  std::string role;
  std::string fullName;
  bool active = true;
};

struct AuthSession {
  std::string token;
  User user;
};

class IUserRepository : public core::IRepository<User> {
 public:
  ~IUserRepository() override = default;
  virtual std::optional<User> findByUsername(const std::string& username) const = 0;
};

}  // namespace clinic::auth
