#include <gtest/gtest.h>

#include "clinic/auth/SqliteUserRepository.hpp"
#include "clinic/core/Database.hpp"

namespace {

using clinic::auth::SqliteUserRepository;
using clinic::auth::User;
using clinic::core::Database;

TEST(UserRepositoryIntegrationTest, CrudAndFindByUsernameInMemory) {
  Database db(":memory:");
  SqliteUserRepository repo(db);

  User created = repo.create({0, "admin1", "hashed_pw", "admin", "System Admin", true});
  EXPECT_GT(created.id, 0);

  auto by_id = repo.findById(created.id);
  ASSERT_TRUE(by_id.has_value());
  EXPECT_EQ(by_id->username, "admin1");
  EXPECT_EQ(by_id->role, "admin");
  EXPECT_TRUE(by_id->active);

  auto by_name = repo.findByUsername("admin1");
  ASSERT_TRUE(by_name.has_value());
  EXPECT_EQ(by_name->id, created.id);

  created.fullName = "Updated Admin";
  created.active = false;
  EXPECT_TRUE(repo.update(created));

  auto updated = repo.findById(created.id);
  ASSERT_TRUE(updated.has_value());
  EXPECT_EQ(updated->fullName, "Updated Admin");
  EXPECT_FALSE(updated->active);

  EXPECT_EQ(repo.findAll().size(), 1u);
  EXPECT_TRUE(repo.remove(created.id));
  EXPECT_FALSE(repo.findById(created.id).has_value());
}

}  // namespace
