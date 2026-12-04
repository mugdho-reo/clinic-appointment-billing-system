#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/Database.hpp"
#include "clinic/doctors/Doctor.hpp"

namespace clinic::doctors {

class SqliteDoctorRepository : public IDoctorRepository {
 public:
  explicit SqliteDoctorRepository(core::Database& db);

  Doctor create(const Doctor& entity) override;
  std::optional<Doctor> findById(int id) const override;
  std::vector<Doctor> findAll() const override;
  bool update(const Doctor& entity) override;
  bool remove(int id) override;

  std::vector<Doctor> findBySpecialty(const std::string& specialty) const override;
  DoctorSchedule addSchedule(const DoctorSchedule& schedule) override;
  std::vector<DoctorSchedule> getSchedules(int doctor_id) const override;
  bool removeSchedule(int doctor_id, int schedule_id) override;

 private:
  core::Database& db_;
};

}  // namespace clinic::doctors
