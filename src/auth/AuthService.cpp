#include "clinic/auth/AuthService.hpp"

namespace clinic::auth {

AuthService::AuthService(IUserRepository& repo, const core::IClock& clock)
    : repo_(repo), clock_(clock) {}

User AuthService::registerUser(const std::string&, const std::string&, const std::string&,
                               const std::string&) {
  return {};
}

AuthSession AuthService::login(const std::string&, const std::string&) const {
  return {};
}
std::optional<User> AuthService::verifyToken(const std::string&) const {
  return std::nullopt;
}
std::vector<User> AuthService::listUsers() const {
  return {};
}
std::string AuthService::hashPassword(const std::string&) {
  return "";
}
bool AuthService::verifyPassword(const std::string&, const std::string&) {
  return false;
}
bool AuthService::isValidRole(const std::string&) {
  return false;
}

}  // namespace clinic::auth
