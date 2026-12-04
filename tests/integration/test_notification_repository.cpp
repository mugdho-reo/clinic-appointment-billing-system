#include <gtest/gtest.h>

#include "clinic/core/Database.hpp"
#include "clinic/notifications/SqliteNotificationRepository.hpp"

namespace {

using clinic::core::Database;
using clinic::notifications::NotificationLog;
using clinic::notifications::SqliteNotificationRepository;

TEST(NotificationRepositoryIntegrationTest, StoresAndQueriesNotificationsInMemory) {
  Database db(":memory:");
  SqliteNotificationRepository repo(db);

  NotificationLog l1 = repo.create(
      {0, "email", "alice@mail.com", "Booked", "Confirmed", "sent", "2026-12-04T12:00:00Z"});
  NotificationLog l2 =
      repo.create({0, "sms", "01711", "Reminder", "Tomorrow 10am", "sent", "2026-12-04T12:05:00Z"});

  EXPECT_GT(l1.id, 0);
  EXPECT_EQ(repo.findAll().size(), 2u);

  auto alice_logs = repo.findByRecipient("alice@mail.com");
  ASSERT_EQ(alice_logs.size(), 1u);
  EXPECT_EQ(alice_logs[0].channel, "email");

  l2.status = "delivered";
  EXPECT_TRUE(repo.update(l2));
  EXPECT_EQ(repo.findById(l2.id)->status, "delivered");

  EXPECT_TRUE(repo.remove(l1.id));
  EXPECT_EQ(repo.findAll().size(), 1u);
}

}  // namespace
