#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>

#include "clinic/auth/AuthService.hpp"
#include "clinic/core/Config.hpp"

namespace {

using clinic::auth::AuthService;
using clinic::auth::IUserRepository;
using clinic::auth::User;
using clinic::core::Config;
using clinic::core::IClock;
using testing::_;
using testing::Return;

class MockUserRepository : public IUserRepository {
 public:
  MOCK_METHOD(User, create, (const User& entity), (override));
  MOCK_METHOD(std::optional<User>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<User>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const User& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::optional<User>, findByUsername, (const std::string& username),
              (const, override));
};

class MockClock : public IClock {
 public:
  MOCK_METHOD(std::string, nowIso, (), (const, override));
  MOCK_METHOD(std::string, todayDate, (), (const, override));
  MOCK_METHOD(int, dayOfWeek, (const std::string& date), (const, override));
};

TEST(AuthServiceTest, RegistersUserWithHashedPasswordAndValidRole) {
  MockUserRepository repo;
  MockClock clock;
  AuthService service(repo, clock);

  EXPECT_CALL(repo, findByUsername("alice")).WillOnce(Return(std::nullopt));
  EXPECT_CALL(repo, create(_)).WillOnce([](const User& u) {
    User created = u;
    created.id = 1;
    return created;
  });

  User created = service.registerUser("alice", "secret123", "receptionist", "Alice Smith");
  EXPECT_EQ(created.id, 1);
  EXPECT_EQ(created.username, "alice");
  EXPECT_EQ(created.role, "receptionist");
  EXPECT_NE(created.passwordHash, "secret123");
  EXPECT_TRUE(AuthService::verifyPassword("secret123", created.passwordHash));
  EXPECT_FALSE(AuthService::verifyPassword("wrong", created.passwordHash));
}

TEST(AuthServiceTest, RejectsInvalidRegistrationInputsAndDuplicateUsername) {
  MockUserRepository repo;
  MockClock clock;
  AuthService service(repo, clock);

  EXPECT_THROW(service.registerUser("ab", "secret123", "admin", "Short"), std::invalid_argument);
  EXPECT_THROW(service.registerUser("alice", "123", "admin", "Short Pass"), std::invalid_argument);
  EXPECT_THROW(service.registerUser("alice", "secret123", "superuser", "Bad Role"),
               std::invalid_argument);
  EXPECT_THROW(service.registerUser("alice", "secret123", "admin", ""), std::invalid_argument);

  User existing{1, "alice", "hash", "admin", "Alice", true};
  EXPECT_CALL(repo, findByUsername("alice")).WillOnce(Return(existing));
  EXPECT_THROW(service.registerUser("alice", "secret123", "admin", "Alice"), std::runtime_error);
}

TEST(AuthServiceTest, LoginIssuesSignedTokenAndVerifyTokenResolvesUser) {
  Config::instance().reset();
  Config::instance().set("auth_secret", "unit-test-secret");

  MockUserRepository repo;
  MockClock clock;
  AuthService service(repo, clock);

  const std::string hash = AuthService::hashPassword("secret123");
  User stored{7, "dr_bob", hash, "doctor", "Dr. Bob", true};

  EXPECT_CALL(repo, findByUsername("dr_bob")).WillOnce(Return(stored));
  EXPECT_CALL(clock, nowIso()).WillOnce(Return("2026-12-04T10:00:00Z"));

  auto session = service.login("dr_bob", "secret123");
  EXPECT_FALSE(session.token.empty());
  EXPECT_EQ(session.user.id, 7);
  EXPECT_EQ(session.user.role, "doctor");

  EXPECT_CALL(repo, findById(7)).WillOnce(Return(stored));
  auto verified = service.verifyToken(session.token);
  ASSERT_TRUE(verified.has_value());
  EXPECT_EQ(verified->username, "dr_bob");

  EXPECT_FALSE(service.verifyToken("tampered.token.value").has_value());
}

TEST(AuthServiceTest, LoginFailsForWrongPasswordOrInactiveUser) {
  MockUserRepository repo;
  MockClock clock;
  AuthService service(repo, clock);

  User inactive{2, "locked", AuthService::hashPassword("pass123"), "patient", "Locked User", false};
  EXPECT_CALL(repo, findByUsername("locked")).WillOnce(Return(inactive));
  EXPECT_THROW(service.login("locked", "pass123"), std::runtime_error);

  User active{3, "bob", AuthService::hashPassword("pass123"), "patient", "Bob", true};
  EXPECT_CALL(repo, findByUsername("bob")).WillOnce(Return(active));
  EXPECT_THROW(service.login("bob", "wrongpass"), std::runtime_error);
}

}  // namespace
