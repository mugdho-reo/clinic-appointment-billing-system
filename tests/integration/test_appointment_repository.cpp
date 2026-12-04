#include <gtest/gtest.h>

#include "clinic/appointments/SqliteAppointmentRepository.hpp"
#include "clinic/core/Database.hpp"
#include "clinic/doctors/SqliteDoctorRepository.hpp"
#include "clinic/patients/SqlitePatientRepository.hpp"

namespace {

using clinic::appointments::Appointment;
using clinic::appointments::SqliteAppointmentRepository;
using clinic::core::Database;
using clinic::doctors::Doctor;
using clinic::doctors::SqliteDoctorRepository;
using clinic::patients::Patient;
using clinic::patients::SqlitePatientRepository;

TEST(AppointmentRepositoryIntegrationTest, CrudAndFilteredQueriesInMemory) {
  Database db(":memory:");
  SqlitePatientRepository patients(db);
  SqliteDoctorRepository doctors(db);
  SqliteAppointmentRepository appts(db);

  Patient p = patients.create(
      {0, "Test Patient", "01711", "p@mail.com", "1991-01-01", "", 0, "2026-12-01"});
  Doctor d = doctors.create({0, "Dr. Test", "ENT", 700.0, "01811", "d@clinic.com"});

  Appointment a1 =
      appts.create({0, p.id, d.id, "2026-12-10", "10:00", "10:30", "scheduled", "Ear pain"});
  Appointment a2 =
      appts.create({0, p.id, d.id, "2026-12-11", "11:00", "11:30", "cancelled", "Moved"});
  EXPECT_GT(a1.id, 0);

  auto by_doc_date = appts.findByDoctorAndDate(d.id, "2026-12-10");
  ASSERT_EQ(by_doc_date.size(), 1u);
  EXPECT_EQ(by_doc_date[0].id, a1.id);

  auto scheduled_only = appts.findFiltered(p.id, d.id, "", "scheduled");
  ASSERT_EQ(scheduled_only.size(), 1u);
  EXPECT_EQ(scheduled_only[0].id, a1.id);

  a1.status = "completed";
  EXPECT_TRUE(appts.update(a1));
  EXPECT_EQ(appts.findById(a1.id)->status, "completed");

  EXPECT_EQ(appts.findAll().size(), 2u);
  EXPECT_TRUE(appts.remove(a2.id));
  EXPECT_EQ(appts.findAll().size(), 1u);
}

}  // namespace
