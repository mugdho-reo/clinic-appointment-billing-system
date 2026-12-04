#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/appointments/Appointment.hpp"
#include "clinic/core/Database.hpp"

namespace clinic::appointments {

class SqliteAppointmentRepository : public IAppointmentRepository {
 public:
  explicit SqliteAppointmentRepository(core::Database& db);

  Appointment create(const Appointment& entity) override;
  std::optional<Appointment> findById(int id) const override;
  std::vector<Appointment> findAll() const override;
  bool update(const Appointment& entity) override;
  bool remove(int id) override;

  std::vector<Appointment> findByDoctorAndDate(int doctor_id,
                                               const std::string& date) const override;
  std::vector<Appointment> findFiltered(std::optional<int> patient_id, std::optional<int> doctor_id,
                                        const std::string& date,
                                        const std::string& status) const override;

 private:
  core::Database& db_;
};

}  // namespace clinic::appointments
