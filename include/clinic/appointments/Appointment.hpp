#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/IRepository.hpp"

namespace clinic::appointments {

struct Appointment {
  int id = 0;
  int patientId = 0;
  int doctorId = 0;
  std::string date;
  std::string startTime;
  std::string endTime;
  std::string status = "scheduled";
  std::string notes;
};

class IAppointmentRepository : public core::IRepository<Appointment> {
 public:
  ~IAppointmentRepository() override = default;
  virtual std::vector<Appointment> findByDoctorAndDate(int doctor_id,
                                                       const std::string& date) const = 0;
  virtual std::vector<Appointment> findFiltered(std::optional<int> patient_id,
                                                std::optional<int> doctor_id,
                                                const std::string& date,
                                                const std::string& status) const = 0;
};

}  // namespace clinic::appointments
