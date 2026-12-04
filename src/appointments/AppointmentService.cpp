#include "clinic/appointments/AppointmentService.hpp"

#include <stdexcept>

#include "clinic/doctors/DoctorService.hpp"

namespace clinic::appointments {

AppointmentService::AppointmentService(IAppointmentRepository& appt_repo,
                                       patients::IPatientRepository& patient_repo,
                                       doctors::IDoctorRepository& doctor_repo,
                                       const core::IClock& clock,
                                       notifications::AppointmentEvents& events)
    : appt_repo_(appt_repo),
      patient_repo_(patient_repo),
      doctor_repo_(doctor_repo),
      clock_(clock),
      events_(events) {}

void AppointmentService::ensureAvailableSlot(int doctor_id, const std::string& date,
                                             const std::string& start_time,
                                             const std::string& end_time,
                                             int exclude_appointment_id) const {
  const int start_min = doctors::DoctorService::parseTimeMinutes(start_time);
  const int end_min = doctors::DoctorService::parseTimeMinutes(end_time);
  if (start_min >= end_min) {
    throw std::invalid_argument("Appointment startTime must be before endTime");
  }

  const int dow = clock_.dayOfWeek(date);
  const auto schedules = doctor_repo_.getSchedules(doctor_id);
  bool fits_schedule = false;
  for (const auto& s : schedules) {
    if (s.dayOfWeek == dow) {
      const int sched_start = doctors::DoctorService::parseTimeMinutes(s.startTime);
      const int sched_end = doctors::DoctorService::parseTimeMinutes(s.endTime);
      if (start_min >= sched_start && end_min <= sched_end) {
        fits_schedule = true;
        break;
      }
    }
  }
  if (!fits_schedule) {
    throw std::runtime_error("Requested slot is outside doctor's schedule");
  }

  const auto existing = appt_repo_.findByDoctorAndDate(doctor_id, date);
  for (const auto& appt : existing) {
    if (appt.id == exclude_appointment_id || appt.status == "cancelled") {
      continue;
    }
    const int ex_start = doctors::DoctorService::parseTimeMinutes(appt.startTime);
    const int ex_end = doctors::DoctorService::parseTimeMinutes(appt.endTime);
    if (start_min < ex_end && end_min > ex_start) {
      throw std::runtime_error("Appointment conflicts with an existing booking");
    }
  }
}

Appointment AppointmentService::bookAppointment(const Appointment& input) {
  auto patient = patient_repo_.findById(input.patientId);
  if (!patient.has_value()) {
    throw std::runtime_error("Patient not found");
  }
  if (!doctor_repo_.findById(input.doctorId).has_value()) {
    throw std::runtime_error("Doctor not found");
  }

  ensureAvailableSlot(input.doctorId, input.date, input.startTime, input.endTime);

  Appointment to_create = input;
  to_create.status = "scheduled";
  Appointment created = appt_repo_.create(to_create);

  events_.notify({notifications::AppointmentEventType::Booked, created.id, created.patientId,
                  created.doctorId, created.date, created.startTime, patient->email,
                  created.notes});
  return created;
}

Appointment AppointmentService::rescheduleAppointment(int id, const std::string& date,
                                                      const std::string& start_time,
                                                      const std::string& end_time) {
  auto existing = appt_repo_.findById(id);
  if (!existing.has_value()) {
    throw std::runtime_error("Appointment not found");
  }
  if (existing->status != "scheduled") {
    throw std::runtime_error("Only scheduled appointments can be rescheduled");
  }

  ensureAvailableSlot(existing->doctorId, date, start_time, end_time, id);
  existing->date = date;
  existing->startTime = start_time;
  existing->endTime = end_time;
  if (!appt_repo_.update(*existing)) {
    throw std::runtime_error("Failed to reschedule appointment");
  }

  auto patient = patient_repo_.findById(existing->patientId);
  events_.notify({notifications::AppointmentEventType::Rescheduled, existing->id,
                  existing->patientId, existing->doctorId, existing->date, existing->startTime,
                  patient ? patient->email : "", existing->notes});
  return *existing;
}

Appointment AppointmentService::cancelAppointment(int id, const std::string& reason) {
  auto existing = appt_repo_.findById(id);
  if (!existing.has_value()) {
    throw std::runtime_error("Appointment not found");
  }
  if (existing->status == "completed") {
    throw std::runtime_error("Completed appointments cannot be cancelled");
  }
  existing->status = "cancelled";
  if (!reason.empty()) {
    existing->notes = reason;
  }
  if (!appt_repo_.update(*existing)) {
    throw std::runtime_error("Failed to cancel appointment");
  }

  auto patient = patient_repo_.findById(existing->patientId);
  events_.notify({notifications::AppointmentEventType::Cancelled, existing->id, existing->patientId,
                  existing->doctorId, existing->date, existing->startTime,
                  patient ? patient->email : "", reason});
  return *existing;
}

Appointment AppointmentService::completeAppointment(int id) {
  auto existing = appt_repo_.findById(id);
  if (!existing.has_value()) {
    throw std::runtime_error("Appointment not found");
  }
  if (existing->status != "scheduled") {
    throw std::runtime_error("Only scheduled appointments can be completed");
  }
  existing->status = "completed";
  if (!appt_repo_.update(*existing)) {
    throw std::runtime_error("Failed to complete appointment");
  }

  auto patient = patient_repo_.findById(existing->patientId);
  events_.notify({notifications::AppointmentEventType::Completed, existing->id, existing->patientId,
                  existing->doctorId, existing->date, existing->startTime,
                  patient ? patient->email : "", existing->notes});
  return *existing;
}

std::optional<Appointment> AppointmentService::getAppointment(int id) const {
  return appt_repo_.findById(id);
}

std::vector<Appointment> AppointmentService::listAppointments(std::optional<int> patient_id,
                                                              std::optional<int> doctor_id,
                                                              const std::string& date,
                                                              const std::string& status) const {
  return appt_repo_.findFiltered(patient_id, doctor_id, date, status);
}

}  // namespace clinic::appointments
