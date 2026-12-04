#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/doctors/Doctor.hpp"

namespace clinic::doctors {

class DoctorService {
 public:
  explicit DoctorService(IDoctorRepository& repo);

  Doctor createDoctor(const Doctor& input);
  std::optional<Doctor> getDoctor(int id) const;
  std::vector<Doctor> listDoctors(const std::string& specialty = "") const;
  Doctor updateDoctor(int id, const Doctor& input);
  bool deleteDoctor(int id);

  DoctorSchedule addSchedule(int doctor_id, const DoctorSchedule& input);
  std::vector<DoctorSchedule> getSchedules(int doctor_id) const;
  bool removeSchedule(int doctor_id, int schedule_id);

  static int parseTimeMinutes(const std::string& hh_mm);

 private:
  static void validateDoctor(const Doctor& input);
  IDoctorRepository& repo_;
};

}  // namespace clinic::doctors
