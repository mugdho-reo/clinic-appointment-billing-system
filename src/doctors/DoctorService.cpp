#include "clinic/doctors/DoctorService.hpp"

#include <cctype>
#include <cstdio>
#include <stdexcept>

namespace clinic::doctors {

DoctorService::DoctorService(IDoctorRepository& repo) : repo_(repo) {}

int DoctorService::parseTimeMinutes(const std::string& hh_mm) {
  if (hh_mm.size() != 5 || hh_mm[2] != ':' || !std::isdigit(static_cast<unsigned char>(hh_mm[0])) ||
      !std::isdigit(static_cast<unsigned char>(hh_mm[1])) ||
      !std::isdigit(static_cast<unsigned char>(hh_mm[3])) ||
      !std::isdigit(static_cast<unsigned char>(hh_mm[4]))) {
    throw std::invalid_argument("Invalid time format, expected HH:MM: " + hh_mm);
  }
  int hh = 0;
  int mm = 0;
  std::sscanf(hh_mm.c_str(), "%2d:%2d", &hh, &mm);
  if (hh < 0 || hh > 23 || mm < 0 || mm > 59) {
    throw std::invalid_argument("Time out of range: " + hh_mm);
  }
  return hh * 60 + mm;
}

void DoctorService::validateDoctor(const Doctor& input) {
  if (input.name.empty()) {
    throw std::invalid_argument("Doctor name is required");
  }
  if (input.specialty.empty()) {
    throw std::invalid_argument("Doctor specialty is required");
  }
  if (input.consultationFee < 0.0) {
    throw std::invalid_argument("Consultation fee cannot be negative");
  }
}

Doctor DoctorService::createDoctor(const Doctor& input) {
  validateDoctor(input);
  return repo_.create(input);
}

std::optional<Doctor> DoctorService::getDoctor(int id) const {
  return repo_.findById(id);
}

std::vector<Doctor> DoctorService::listDoctors(const std::string& specialty) const {
  if (specialty.empty()) {
    return repo_.findAll();
  }
  return repo_.findBySpecialty(specialty);
}

Doctor DoctorService::updateDoctor(int id, const Doctor& input) {
  validateDoctor(input);
  if (!repo_.findById(id).has_value()) {
    throw std::runtime_error("Doctor not found");
  }
  Doctor updated = input;
  updated.id = id;
  if (!repo_.update(updated)) {
    throw std::runtime_error("Failed to update doctor");
  }
  return updated;
}

bool DoctorService::deleteDoctor(int id) {
  return repo_.remove(id);
}

DoctorSchedule DoctorService::addSchedule(int doctor_id, const DoctorSchedule& input) {
  if (!repo_.findById(doctor_id).has_value()) {
    throw std::runtime_error("Doctor not found");
  }
  if (input.dayOfWeek < 0 || input.dayOfWeek > 6) {
    throw std::invalid_argument("dayOfWeek must be between 0 and 6");
  }
  if (input.slotMinutes <= 0) {
    throw std::invalid_argument("slotMinutes must be positive");
  }
  const int start_min = parseTimeMinutes(input.startTime);
  const int end_min = parseTimeMinutes(input.endTime);
  if (start_min >= end_min) {
    throw std::invalid_argument("Schedule startTime must be before endTime");
  }

  for (const auto& existing : repo_.getSchedules(doctor_id)) {
    if (existing.dayOfWeek == input.dayOfWeek) {
      const int ex_start = parseTimeMinutes(existing.startTime);
      const int ex_end = parseTimeMinutes(existing.endTime);
      if (start_min < ex_end && end_min > ex_start) {
        throw std::runtime_error("Schedule window overlaps with an existing schedule");
      }
    }
  }

  DoctorSchedule to_create = input;
  to_create.doctorId = doctor_id;
  return repo_.addSchedule(to_create);
}

std::vector<DoctorSchedule> DoctorService::getSchedules(int doctor_id) const {
  return repo_.getSchedules(doctor_id);
}

bool DoctorService::removeSchedule(int doctor_id, int schedule_id) {
  return repo_.removeSchedule(doctor_id, schedule_id);
}

}  // namespace clinic::doctors
