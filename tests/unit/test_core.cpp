#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "clinic/core/Config.hpp"
#include "clinic/core/IClock.hpp"
#include "clinic/core/Logger.hpp"

namespace {

using clinic::core::Config;
using clinic::core::IClock;
using clinic::core::Logger;
using clinic::core::LogLevel;
using clinic::core::SystemClock;

class MockClock : public IClock {
 public:
  MOCK_METHOD(std::string, nowIso, (), (const, override));
  MOCK_METHOD(std::string, todayDate, (), (const, override));
  MOCK_METHOD(int, dayOfWeek, (const std::string& date), (const, override));
};

TEST(ConfigTest, SingletonReturnsSameInstanceAndStoresValues) {
  auto& c1 = Config::instance();
  auto& c2 = Config::instance();
  EXPECT_EQ(&c1, &c2);

  c1.reset();
  c1.set("db_path", ":memory:");
  c1.set("port", "8080");

  EXPECT_TRUE(c2.has("db_path"));
  EXPECT_EQ(c2.get("db_path"), ":memory:");
  EXPECT_EQ(c2.get("missing", "fallback"), "fallback");
  EXPECT_EQ(c2.getInt("port", 0), 8080);
  EXPECT_EQ(c2.getInt("bad_int", 42), 42);
}

TEST(LoggerTest, SingletonFiltersByLevelAndRetainsEntries) {
  auto& l1 = Logger::instance();
  auto& l2 = Logger::instance();
  EXPECT_EQ(&l1, &l2);

  l1.clear();
  l1.setLevel(LogLevel::Warn);
  l1.info("ignored info");
  l1.warn("disk space low");
  l1.error("db failure");

  auto logs = l2.entries();
  ASSERT_EQ(logs.size(), 2u);
  EXPECT_NE(logs[0].find("[WARN] disk space low"), std::string::npos);
  EXPECT_NE(logs[1].find("[ERROR] db failure"), std::string::npos);
  l1.setLevel(LogLevel::Info);
}

TEST(ClockTest, SystemClockFormatsIsoDateAndComputesDayOfWeek) {
  SystemClock clock;
  EXPECT_GE(clock.nowIso().size(), 19u);
  EXPECT_EQ(clock.todayDate().size(), 10u);
  // 2026-12-04 is Friday (5)
  EXPECT_EQ(clock.dayOfWeek("2026-12-04"), 5);
  // 2026-12-06 is Sunday (0)
  EXPECT_EQ(clock.dayOfWeek("2026-12-06"), 0);
}

TEST(ClockTest, MockClockWorksWithGoogleMock) {
  MockClock mock;
  EXPECT_CALL(mock, todayDate()).WillOnce(testing::Return("2026-12-10"));
  EXPECT_EQ(mock.todayDate(), "2026-12-10");
}

}  // namespace
