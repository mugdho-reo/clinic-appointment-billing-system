#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/auth/User.hpp"
#include "clinic/core/IClock.hpp"

namespace clinic::auth {

class AuthService {
 public:
  AuthService(IUserRepository& repo, const core::IClock& clock);

  User registerUser(const std::string& username, const std::string& password,
                    const std::string& role, const std::string& full_name);
  AuthSession login(const std::string& username, const std::string& password) const;
  std::optional<User> verifyToken(const std::string& token) const;
  std::vector<User> listUsers() const;

  static std::string hashPassword(const std::string& password);
  static bool verifyPassword(const std::string& password, const std::string& stored_hash);
  static bool isValidRole(const std::string& role);

 private:
  IUserRepository& repo_;
  const core::IClock& clock_;
};

}  // namespace clinic::auth
