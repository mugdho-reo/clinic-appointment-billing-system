#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>

#include "clinic/patients/PatientService.hpp"

namespace {

using clinic::core::IClock;
using clinic::patients::IPatientRepository;
using clinic::patients::Patient;
using clinic::patients::PatientService;
using testing::_;
using testing::Return;

class MockPatientRepository : public IPatientRepository {
 public:
  MOCK_METHOD(Patient, create, (const Patient& entity), (override));
  MOCK_METHOD(std::optional<Patient>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Patient>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Patient& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Patient>, searchByNameOrPhone, (const std::string& query),
              (const, override));
};

class MockClock : public IClock {
 public:
  MOCK_METHOD(std::string, nowIso, (), (const, override));
  MOCK_METHOD(std::string, todayDate, (), (const, override));
  MOCK_METHOD(int, dayOfWeek, (const std::string& date), (const, override));
};

TEST(PatientServiceTest, CreatesPatientWithTimestampAndValidData) {
  MockPatientRepository repo;
  MockClock clock;
  PatientService service(repo, clock);

  EXPECT_CALL(clock, nowIso()).WillOnce(Return("2026-12-04T11:00:00Z"));
  EXPECT_CALL(repo, create(_)).WillOnce([](const Patient& p) {
    Patient out = p;
    out.id = 10;
    return out;
  });

  Patient input{0, "John Doe", "01711000001", "john@example.com", "1990-05-14", "INS-99", 0, ""};
  Patient created = service.createPatient(input);

  EXPECT_EQ(created.id, 10);
  EXPECT_EQ(created.name, "John Doe");
  EXPECT_EQ(created.createdAt, "2026-12-04T11:00:00Z");
}

TEST(PatientServiceTest, RejectsInvalidPatientData) {
  MockPatientRepository repo;
  MockClock clock;
  PatientService service(repo, clock);

  EXPECT_THROW(service.createPatient({0, "", "01711", "a@b.com", "1990-01-01", "", 0, ""}),
               std::invalid_argument);
  EXPECT_THROW(service.createPatient({0, "Jane", "", "a@b.com", "1990-01-01", "", 0, ""}),
               std::invalid_argument);
  EXPECT_THROW(service.createPatient({0, "Jane", "01711", "bad-email", "1990-01-01", "", 0, ""}),
               std::invalid_argument);
  EXPECT_THROW(service.createPatient({0, "Jane", "01711", "a@b.com", "1990/01/01", "", 0, ""}),
               std::invalid_argument);
}

TEST(PatientServiceTest, ListsSearchesUpdatesAndRecordsVisit) {
  MockPatientRepository repo;
  MockClock clock;
  PatientService service(repo, clock);

  Patient p1{1, "Alice Rahman",        "01711223344", "alice@mail.com", "1958-03-10", "INS-1",
             2, "2026-01-01T00:00:00Z"};
  EXPECT_CALL(repo, findAll()).WillOnce(Return(std::vector<Patient>{p1}));
  EXPECT_EQ(service.listPatients().size(), 1u);

  EXPECT_CALL(repo, searchByNameOrPhone("Alice")).WillOnce(Return(std::vector<Patient>{p1}));
  EXPECT_EQ(service.listPatients("Alice").size(), 1u);

  EXPECT_CALL(repo, findById(1)).WillOnce(Return(p1));
  EXPECT_CALL(repo, update(_)).WillOnce(Return(true));
  Patient updated_in = p1;
  updated_in.phone = "01899887766";
  Patient updated = service.updatePatient(1, updated_in);
  EXPECT_EQ(updated.phone, "01899887766");
  EXPECT_EQ(updated.createdAt, "2026-01-01T00:00:00Z");

  EXPECT_CALL(repo, findById(1)).WillOnce(Return(p1));
  EXPECT_CALL(repo, update(_)).WillOnce(Return(true));
  Patient visited = service.recordVisit(1);
  EXPECT_EQ(visited.visitCount, 3);

  EXPECT_CALL(repo, findById(999)).WillOnce(Return(std::nullopt));
  EXPECT_THROW(service.updatePatient(999, updated_in), std::runtime_error);
}

}  // namespace
