#include <gtest/gtest.h>

#include "clinic/core/Database.hpp"
#include "clinic/patients/SqlitePatientRepository.hpp"

namespace {

using clinic::core::Database;
using clinic::patients::Patient;
using clinic::patients::SqlitePatientRepository;

TEST(PatientRepositoryIntegrationTest, CrudAndSearchInMemory) {
  Database db(":memory:");
  SqlitePatientRepository repo(db);

  Patient p1 = repo.create(
      {0, "Rahim Uddin", "01710001111", "rahim@mail.com", "1980-02-02", "INS-10", 1, "2026-12-01"});
  Patient p2 = repo.create(
      {0, "Karim Ali", "01820002222", "karim@mail.com", "1992-07-15", "", 0, "2026-12-01"});

  EXPECT_GT(p1.id, 0);
  EXPECT_GT(p2.id, p1.id);

  auto found = repo.findById(p1.id);
  ASSERT_TRUE(found.has_value());
  EXPECT_EQ(found->name, "Rahim Uddin");
  EXPECT_EQ(found->insuranceId, "INS-10");

  auto by_name = repo.searchByNameOrPhone("Rahim");
  ASSERT_EQ(by_name.size(), 1u);
  EXPECT_EQ(by_name[0].id, p1.id);

  auto by_phone = repo.searchByNameOrPhone("0182000");
  ASSERT_EQ(by_phone.size(), 1u);
  EXPECT_EQ(by_phone[0].id, p2.id);

  p1.visitCount = 5;
  p1.email = "rahim.new@mail.com";
  EXPECT_TRUE(repo.update(p1));

  auto updated = repo.findById(p1.id);
  ASSERT_TRUE(updated.has_value());
  EXPECT_EQ(updated->visitCount, 5);
  EXPECT_EQ(updated->email, "rahim.new@mail.com");

  EXPECT_EQ(repo.findAll().size(), 2u);
  EXPECT_TRUE(repo.remove(p2.id));
  EXPECT_EQ(repo.findAll().size(), 1u);
}

}  // namespace
