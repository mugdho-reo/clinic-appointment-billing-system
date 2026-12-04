#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>

#include "clinic/appointments/AppointmentService.hpp"
#include "clinic/notifications/AuditLogger.hpp"

namespace {

using clinic::appointments::Appointment;
using clinic::appointments::AppointmentService;
using clinic::appointments::IAppointmentRepository;
using clinic::core::IClock;
using clinic::doctors::Doctor;
using clinic::doctors::DoctorSchedule;
using clinic::doctors::IDoctorRepository;
using clinic::notifications::AppointmentEvents;
using clinic::notifications::AuditLogger;
using clinic::patients::IPatientRepository;
using clinic::patients::Patient;
using testing::_;
using testing::Return;

class MockAppointmentRepository : public IAppointmentRepository {
 public:
  MOCK_METHOD(Appointment, create, (const Appointment& entity), (override));
  MOCK_METHOD(std::optional<Appointment>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Appointment>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Appointment& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Appointment>, findByDoctorAndDate,
              (int doctor_id, const std::string& date), (const, override));
  MOCK_METHOD(std::vector<Appointment>, findFiltered,
              (std::optional<int> patient_id, std::optional<int> doctor_id, const std::string& date,
               const std::string& status),
              (const, override));
};

class MockPatientRepo : public IPatientRepository {
 public:
  MOCK_METHOD(Patient, create, (const Patient& entity), (override));
  MOCK_METHOD(std::optional<Patient>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Patient>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Patient& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Patient>, searchByNameOrPhone, (const std::string& query),
              (const, override));
};

class MockDoctorRepo : public IDoctorRepository {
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

class MockClock : public IClock {
 public:
  MOCK_METHOD(std::string, nowIso, (), (const, override));
  MOCK_METHOD(std::string, todayDate, (), (const, override));
  MOCK_METHOD(int, dayOfWeek, (const std::string& date), (const, override));
};

TEST(AppointmentServiceTest, BooksValidAppointmentAndPublishesEvent) {
  MockAppointmentRepository appt_repo;
  MockPatientRepo patient_repo;
  MockDoctorRepo doctor_repo;
  MockClock clock;
  AppointmentEvents events;
  AuditLogger audit;
  events.subscribe(&audit);

  AppointmentService service(appt_repo, patient_repo, doctor_repo, clock, events);

  Patient pat{1, "Alice", "01711", "alice@mail.com", "1990-01-01", "", 0, "2026-01-01"};
  Doctor doc{2, "Dr. Bob", "Cardiology", 1200.0, "01811", "bob@clinic.com"};
  DoctorSchedule sched{1, 2, 4, "09:00", "17:00", 30};  // Thursday (4)

  EXPECT_CALL(patient_repo, findById(1)).WillOnce(Return(pat));
  EXPECT_CALL(doctor_repo, findById(2)).WillOnce(Return(doc));
  EXPECT_CALL(clock, dayOfWeek("2026-12-10")).WillOnce(Return(4));
  EXPECT_CALL(doctor_repo, getSchedules(2)).WillOnce(Return(std::vector<DoctorSchedule>{sched}));
  EXPECT_CALL(appt_repo, findByDoctorAndDate(2, "2026-12-10"))
      .WillOnce(Return(std::vector<Appointment>{}));
  EXPECT_CALL(appt_repo, create(_)).WillOnce([](const Appointment& a) {
    Appointment out = a;
    out.id = 50;
    return out;
  });

  Appointment booked =
      service.bookAppointment({0, 1, 2, "2026-12-10", "10:00", "10:30", "scheduled", "Checkup"});

  EXPECT_EQ(booked.id, 50);
  EXPECT_EQ(booked.status, "scheduled");
  ASSERT_EQ(audit.history().size(), 1u);
  EXPECT_NE(audit.history()[0].find("event=booked"), std::string::npos);
}

TEST(AppointmentServiceTest, DetectsOverlapConflictAndOutsideDoctorSchedule) {
  MockAppointmentRepository appt_repo;
  MockPatientRepo patient_repo;
  MockDoctorRepo doctor_repo;
  MockClock clock;
  AppointmentEvents events;
  AppointmentService service(appt_repo, patient_repo, doctor_repo, clock, events);

  Patient pat{1, "Alice", "01711", "alice@mail.com", "1990-01-01", "", 0, "2026-01-01"};
  Doctor doc{2, "Dr. Bob", "Cardiology", 1200.0, "01811", "bob@clinic.com"};
  DoctorSchedule sched{1, 2, 4, "09:00", "12:00", 30};

  EXPECT_CALL(patient_repo, findById(1)).WillRepeatedly(Return(pat));
  EXPECT_CALL(doctor_repo, findById(2)).WillRepeatedly(Return(doc));
  EXPECT_CALL(clock, dayOfWeek("2026-12-10")).WillRepeatedly(Return(4));
  EXPECT_CALL(doctor_repo, getSchedules(2))
      .WillRepeatedly(Return(std::vector<DoctorSchedule>{sched}));

  // Outside doctor schedule window (13:00-13:30)
  EXPECT_THROW(service.bookAppointment({0, 1, 2, "2026-12-10", "13:00", "13:30", "", ""}),
               std::runtime_error);

  // Overlapping existing scheduled appointment (10:00-10:30 vs 10:15-10:45)
  Appointment existing{10, 99, 2, "2026-12-10", "10:00", "10:30", "scheduled", ""};
  Appointment cancelled{11, 99, 2, "2026-12-10", "11:00", "11:30", "cancelled", ""};
  EXPECT_CALL(appt_repo, findByDoctorAndDate(2, "2026-12-10"))
      .WillOnce(Return(std::vector<Appointment>{existing, cancelled}))
      .WillOnce(Return(std::vector<Appointment>{existing, cancelled}));

  EXPECT_THROW(service.bookAppointment({0, 1, 2, "2026-12-10", "10:15", "10:45", "", ""}),
               std::runtime_error);

  // Cancelled slot at 11:00-11:30 does not conflict
  EXPECT_CALL(appt_repo, create(_)).WillOnce([](const Appointment& a) {
    Appointment out = a;
    out.id = 51;
    return out;
  });
  Appointment ok = service.bookAppointment({0, 1, 2, "2026-12-10", "11:00", "11:30", "", ""});
  EXPECT_EQ(ok.id, 51);
}

TEST(AppointmentServiceTest, ReschedulesCancelsAndCompletesAppointments) {
  MockAppointmentRepository appt_repo;
  MockPatientRepo patient_repo;
  MockDoctorRepo doctor_repo;
  MockClock clock;
  AppointmentEvents events;
  AuditLogger audit;
  events.subscribe(&audit);

  AppointmentService service(appt_repo, patient_repo, doctor_repo, clock, events);

  Appointment existing{5, 1, 2, "2026-12-10", "10:00", "10:30", "scheduled", "Initial"};
  Patient pat{1, "Alice", "01711", "alice@mail.com", "1990-01-01", "", 0, "2026-01-01"};
  DoctorSchedule sched{1, 2, 4, "09:00", "17:00", 30};

  EXPECT_CALL(appt_repo, findById(5)).WillOnce(Return(existing));
  EXPECT_CALL(clock, dayOfWeek("2026-12-10")).WillOnce(Return(4));
  EXPECT_CALL(doctor_repo, getSchedules(2)).WillOnce(Return(std::vector<DoctorSchedule>{sched}));
  EXPECT_CALL(appt_repo, findByDoctorAndDate(2, "2026-12-10"))
      .WillOnce(Return(std::vector<Appointment>{existing}));
  EXPECT_CALL(appt_repo, update(_)).WillOnce(Return(true));
  EXPECT_CALL(patient_repo, findById(1)).WillRepeatedly(Return(pat));

  Appointment resched = service.rescheduleAppointment(5, "2026-12-10", "10:15", "10:45");
  EXPECT_EQ(resched.startTime, "10:15");

  EXPECT_CALL(appt_repo, findById(5)).WillOnce(Return(resched));
  EXPECT_CALL(appt_repo, update(_)).WillOnce(Return(true));
  Appointment completed = service.completeAppointment(5);
  EXPECT_EQ(completed.status, "completed");

  EXPECT_CALL(appt_repo, findById(6)).WillOnce(Return(existing));
  EXPECT_CALL(appt_repo, update(_)).WillOnce(Return(true));
  Appointment cancelled = service.cancelAppointment(6, "Patient request");
  EXPECT_EQ(cancelled.status, "cancelled");
  EXPECT_EQ(audit.history().size(), 3u);
}

}  // namespace
