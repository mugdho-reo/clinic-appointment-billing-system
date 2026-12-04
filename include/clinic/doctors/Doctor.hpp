#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/IRepository.hpp"

namespace clinic::doctors {

struct Doctor {
  int id = 0;
  std::string name;
  std::string specialty;
  double consultationFee = 0.0;
  std::string phone;
  std::string email;
};

struct DoctorSchedule {
  int id = 0;
  int doctorId = 0;
  int dayOfWeek = 0;  // 0=Sunday .. 6=Saturday
  std::string startTime;
  std::string endTime;
  int slotMinutes = 30;
};

class IDoctorRepository : public core::IRepository<Doctor> {
 public:
  ~IDoctorRepository() override = default;
  virtual std::vector<Doctor> findBySpecialty(const std::string& specialty) const = 0;
  virtual DoctorSchedule addSchedule(const DoctorSchedule& schedule) = 0;
  virtual std::vector<DoctorSchedule> getSchedules(int doctor_id) const = 0;
  virtual bool removeSchedule(int doctor_id, int schedule_id) = 0;
};

}  // namespace clinic::doctors
