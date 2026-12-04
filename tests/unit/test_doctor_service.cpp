#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>

#include "clinic/doctors/DoctorService.hpp"

namespace {

using clinic::doctors::Doctor;
using clinic::doctors::DoctorSchedule;
using clinic::doctors::DoctorService;
using clinic::doctors::IDoctorRepository;
using testing::_;
using testing::Return;

class MockDoctorRepository : public IDoctorRepository {
 public:
  MOCK_METHOD(Doctor, create, (const Doctor& entity), (override));
  MOCK_METHOD(std::optional<Doctor>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Doctor>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Doctor& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Doctor>, findBySpecialty, (const std::string& specialty),
              (const, override));
  MOCK_METHOD(DoctorSchedule, addSchedule, (const DoctorSchedule& schedule), (override));
  MOCK_METHOD(std::vector<DoctorSchedule>, getSchedules, (int doctor_id), (const, override));
  MOCK_METHOD(bool, removeSchedule, (int doctor_id, int schedule_id), (override));
};

TEST(DoctorServiceTest, CreatesListsAndUpdatesDoctors) {
  MockDoctorRepository repo;
  DoctorService service(repo);

  EXPECT_CALL(repo, create(_)).WillOnce([](const Doctor& d) {
    Doctor out = d;
    out.id = 4;
    return out;
  });
  Doctor created = service.createDoctor(
      {0, "Dr. Ayesha", "Cardiology", 1200.0, "01711112222", "ayesha@clinic.com"});
  EXPECT_EQ(created.id, 4);
  EXPECT_EQ(created.specialty, "Cardiology");

  EXPECT_CALL(repo, findBySpecialty("Cardiology")).WillOnce(Return(std::vector<Doctor>{created}));
  EXPECT_EQ(service.listDoctors("Cardiology").size(), 1u);

  EXPECT_CALL(repo, findById(4)).WillOnce(Return(created));
  EXPECT_CALL(repo, update(_)).WillOnce(Return(true));
  created.consultationFee = 1500.0;
  Doctor updated = service.updateDoctor(4, created);
  EXPECT_DOUBLE_EQ(updated.consultationFee, 1500.0);
}

TEST(DoctorServiceTest, ValidatesDoctorFieldsAndScheduleConflicts) {
  MockDoctorRepository repo;
  DoctorService service(repo);

  EXPECT_THROW(service.createDoctor({0, "", "Cardiology", 500.0, "017", "a@b.com"}),
               std::invalid_argument);
  EXPECT_THROW(service.createDoctor({0, "Dr. X", "Cardiology", -10.0, "017", "a@b.com"}),
               std::invalid_argument);

  Doctor doc{5, "Dr. Karim", "Pediatrics", 800.0, "017", "k@clinic.com"};
  EXPECT_CALL(repo, findById(5)).WillRepeatedly(Return(doc));
  EXPECT_CALL(repo, getSchedules(5))
      .WillOnce(Return(std::vector<DoctorSchedule>{{1, 5, 1, "09:00", "13:00", 30}}))
      .WillOnce(Return(std::vector<DoctorSchedule>{{1, 5, 1, "09:00", "13:00", 30}}));

  // Overlapping window on Monday (dayOfWeek = 1) should throw runtime_error
  EXPECT_THROW(service.addSchedule(5, {0, 5, 1, "12:00", "15:00", 30}), std::runtime_error);

  // Invalid schedule parameters
  EXPECT_THROW(service.addSchedule(5, {0, 5, 9, "09:00", "12:00", 30}), std::invalid_argument);
  EXPECT_THROW(service.addSchedule(5, {0, 5, 1, "14:00", "12:00", 30}), std::invalid_argument);

  // Non-overlapping window succeeds
  EXPECT_CALL(repo, addSchedule(_)).WillOnce([](const DoctorSchedule& s) {
    DoctorSchedule out = s;
    out.id = 2;
    return out;
  });
  DoctorSchedule added = service.addSchedule(5, {0, 5, 1, "14:00", "17:00", 30});
  EXPECT_EQ(added.id, 2);
  EXPECT_EQ(added.doctorId, 5);
}

}  // namespace
