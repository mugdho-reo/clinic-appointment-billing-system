#include "clinic/appointments/AppointmentService.hpp"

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

Appointment AppointmentService::bookAppointment(const Appointment&) {
  return {};
}
Appointment AppointmentService::rescheduleAppointment(int, const std::string&, const std::string&,
                                                      const std::string&) {
  return {};
}
Appointment AppointmentService::cancelAppointment(int, const std::string&) {
  return {};
}
Appointment AppointmentService::completeAppointment(int) {
  return {};
}
std::optional<Appointment> AppointmentService::getAppointment(int) const {
  return std::nullopt;
}
std::vector<Appointment> AppointmentService::listAppointments(std::optional<int>,
                                                              std::optional<int>,
                                                              const std::string&,
                                                              const std::string&) const {
  return {};
}
void AppointmentService::ensureAvailableSlot(int, const std::string&, const std::string&,
                                             const std::string&, int) const {}

}  // namespace clinic::appointments
