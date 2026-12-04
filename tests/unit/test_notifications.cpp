#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <memory>
#include <stdexcept>

#include "clinic/core/Logger.hpp"
#include "clinic/notifications/AppointmentEvents.hpp"
#include "clinic/notifications/AuditLogger.hpp"
#include "clinic/notifications/NotificationFactory.hpp"
#include "clinic/notifications/NotificationService.hpp"

namespace {

using clinic::core::IClock;
using clinic::core::Logger;
using clinic::notifications::AppointmentEvent;
using clinic::notifications::AppointmentEvents;
using clinic::notifications::AppointmentEventType;
using clinic::notifications::AuditLogger;
using clinic::notifications::INotificationRepository;
using clinic::notifications::INotificationSender;
using clinic::notifications::NotificationFactory;
using clinic::notifications::NotificationLog;
using clinic::notifications::NotificationService;
using testing::_;
using testing::Return;

class MockNotificationSender : public INotificationSender {
 public:
  MOCK_METHOD(std::string, channel, (), (const, override));
  MOCK_METHOD(bool, send,
              (const std::string& recipient, const std::string& subject,
               const std::string& message),
              (override));
};

class MockNotificationRepository : public INotificationRepository {
 public:
  MOCK_METHOD(NotificationLog, create, (const NotificationLog& entity), (override));
  MOCK_METHOD(std::optional<NotificationLog>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<NotificationLog>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const NotificationLog& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<NotificationLog>, findByRecipient, (const std::string& recipient),
              (const, override));
};

class MockClock : public IClock {
 public:
  MOCK_METHOD(std::string, nowIso, (), (const, override));
  MOCK_METHOD(std::string, todayDate, (), (const, override));
  MOCK_METHOD(int, dayOfWeek, (const std::string& date), (const, override));
};

TEST(NotificationFactoryTest, CreatesSendersForSupportedChannels) {
  auto email = NotificationFactory::create("email");
  auto sms = NotificationFactory::create("sms");
  auto console = NotificationFactory::create("console");
  ASSERT_NE(email, nullptr);
  ASSERT_NE(sms, nullptr);
  ASSERT_NE(console, nullptr);
  EXPECT_EQ(email->channel(), "email");
  EXPECT_EQ(sms->channel(), "sms");
  EXPECT_EQ(console->channel(), "console");
  EXPECT_TRUE(email->send("p@mail.com", "Appt", "Booked"));
  EXPECT_TRUE(sms->send("+88017", "Appt", "Booked"));
  EXPECT_TRUE(console->send("desk", "Appt", "Booked"));
  EXPECT_THROW(NotificationFactory::create("carrier_pigeon"), std::invalid_argument);
}

TEST(NotificationObserverTest, AppointmentEventsNotifyNotificationServiceAndAuditLogger) {
  Logger::instance().clear();
  MockNotificationRepository repo;
  MockClock clock;

  NotificationService notif_service(repo, clock, [](const std::string& ch) {
    auto sender = std::make_unique<MockNotificationSender>();
    EXPECT_CALL(*sender, channel()).WillRepeatedly(Return(ch));
    EXPECT_CALL(*sender, send(_, _, _)).WillOnce(Return(true));
    return sender;
  });
  AuditLogger audit_logger;

  AppointmentEvents events;
  events.subscribe(&notif_service);
  events.subscribe(&audit_logger);

  EXPECT_CALL(clock, nowIso()).Times(2).WillRepeatedly(Return("2026-12-04T12:00:00Z"));
  EXPECT_CALL(repo, create(_)).Times(2).WillRepeatedly([](const NotificationLog& log) {
    NotificationLog out = log;
    out.id = 1;
    return out;
  });

  AppointmentEvent ev{AppointmentEventType::Booked,
                      11,
                      2,
                      3,
                      "2026-12-10",
                      "10:00",
                      "alice@mail.com",
                      "Routine checkup"};
  events.notify(ev);

  ASSERT_EQ(audit_logger.history().size(), 1u);
  EXPECT_NE(audit_logger.history()[0].find("booked"), std::string::npos);
  EXPECT_FALSE(Logger::instance().entries().empty());

  events.unsubscribe(&audit_logger);
  events.notify({AppointmentEventType::Cancelled, 11, 2, 3, "2026-12-10", "10:00", "", "No show"});
  EXPECT_EQ(audit_logger.history().size(), 1u);
}

TEST(NotificationServiceTest, SendNotificationHandlesFailedDeliveryAndListsLogs) {
  MockNotificationRepository repo;
  MockClock clock;

  NotificationService service(repo, clock, [](const std::string& ch) {
    auto sender = std::make_unique<MockNotificationSender>();
    EXPECT_CALL(*sender, channel()).WillRepeatedly(Return(ch));
    EXPECT_CALL(*sender, send("bob@mail.com", "Reminder", "See you soon")).WillOnce(Return(false));
    return sender;
  });

  EXPECT_CALL(clock, nowIso()).WillOnce(Return("2026-12-04T12:05:00Z"));
  EXPECT_CALL(repo, create(_)).WillOnce([](const NotificationLog& log) {
    NotificationLog out = log;
    out.id = 5;
    return out;
  });

  NotificationLog sent =
      service.sendNotification("email", "bob@mail.com", "Reminder", "See you soon");
  EXPECT_EQ(sent.id, 5);
  EXPECT_EQ(sent.status, "failed");

  EXPECT_CALL(repo, findByRecipient("bob@mail.com"))
      .WillOnce(Return(std::vector<NotificationLog>{sent}));
  EXPECT_EQ(service.listLogs("bob@mail.com").size(), 1u);
}

}  // namespace
