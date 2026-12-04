#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/appointments/Appointment.hpp"
#include "clinic/core/IClock.hpp"
#include "clinic/doctors/Doctor.hpp"
#include "clinic/notifications/AppointmentEvents.hpp"
#include "clinic/patients/Patient.hpp"

namespace clinic::appointments {

class AppointmentService {
 public:
  AppointmentService(IAppointmentRepository& appt_repo, patients::IPatientRepository& patient_repo,
                     doctors::IDoctorRepository& doctor_repo, const core::IClock& clock,
                     notifications::AppointmentEvents& events);

  Appointment bookAppointment(const Appointment& input);
  Appointment rescheduleAppointment(int id, const std::string& date, const std::string& start_time,
                                    const std::string& end_time);
  Appointment cancelAppointment(int id, const std::string& reason = "");
  Appointment completeAppointment(int id);
  std::optional<Appointment> getAppointment(int id) const;
  std::vector<Appointment> listAppointments(std::optional<int> patient_id = std::nullopt,
                                            std::optional<int> doctor_id = std::nullopt,
                                            const std::string& date = "",
                                            const std::string& status = "") const;

 private:
  void ensureAvailableSlot(int doctor_id, const std::string& date, const std::string& start_time,
                           const std::string& end_time, int exclude_appointment_id = -1) const;

  IAppointmentRepository& appt_repo_;
  patients::IPatientRepository& patient_repo_;
  doctors::IDoctorRepository& doctor_repo_;
  const core::IClock& clock_;
  notifications::AppointmentEvents& events_;
};

}  // namespace clinic::appointments
