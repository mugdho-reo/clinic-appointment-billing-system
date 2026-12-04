#include <gtest/gtest.h>

#include "clinic/core/Database.hpp"
#include "clinic/doctors/SqliteDoctorRepository.hpp"

namespace {

using clinic::core::Database;
using clinic::doctors::Doctor;
using clinic::doctors::DoctorSchedule;
using clinic::doctors::SqliteDoctorRepository;

TEST(DoctorRepositoryIntegrationTest, CrudSpecialtyAndSchedulesInMemory) {
  Database db(":memory:");
  SqliteDoctorRepository repo(db);

  Doctor d1 =
      repo.create({0, "Dr. Hasan", "Dermatology", 900.0, "01711110001", "hasan@clinic.com"});
  Doctor d2 = repo.create({0, "Dr. Nila", "Cardiology", 1500.0, "01711110002", "nila@clinic.com"});
  EXPECT_GT(d1.id, 0);

  auto cardio = repo.findBySpecialty("Cardiology");
  ASSERT_EQ(cardio.size(), 1u);
  EXPECT_EQ(cardio[0].id, d2.id);

  DoctorSchedule s1 = repo.addSchedule({0, d1.id, 1, "09:00", "12:00", 30});
  DoctorSchedule s2 = repo.addSchedule({0, d1.id, 3, "14:00", "18:00", 20});
  EXPECT_GT(s1.id, 0);
  EXPECT_EQ(repo.getSchedules(d1.id).size(), 2u);

  EXPECT_TRUE(repo.removeSchedule(d1.id, s1.id));
  EXPECT_EQ(repo.getSchedules(d1.id).size(), 1u);
  EXPECT_EQ(repo.getSchedules(d1.id)[0].id, s2.id);

  d1.consultationFee = 1000.0;
  EXPECT_TRUE(repo.update(d1));
  EXPECT_DOUBLE_EQ(repo.findById(d1.id)->consultationFee, 1000.0);

  EXPECT_TRUE(repo.remove(d1.id));
  EXPECT_TRUE(repo.getSchedules(d1.id).empty());
}

}  // namespace
