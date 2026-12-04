#include "clinic/facade/ClinicFacade.hpp"

namespace clinic::facade {

ClinicFacade::ClinicFacade(const std::string& db_path)
    : db_(db_path),
      user_repo_(db_),
      patient_repo_(db_),
      doctor_repo_(db_),
      notification_repo_(db_),
      appointment_repo_(db_),
      billing_repo_(db_),
      notification_service_(notification_repo_, clock_),
      payment_gateway_(external_processor_),
      auth_service_(user_repo_, clock_),
      patient_service_(patient_repo_, clock_),
      doctor_service_(doctor_repo_),
      appointment_service_(appointment_repo_, patient_repo_, doctor_repo_, clock_, events_),
      billing_service_(billing_repo_, appointment_repo_, patient_repo_, doctor_repo_,
                       payment_gateway_, clock_),
      report_service_(billing_repo_, appointment_repo_, patient_repo_, doctor_repo_) {}

auth::User ClinicFacade::registerUser(const std::string&, const std::string&, const std::string&,
                                      const std::string&) {
  return {};
}
auth::AuthSession ClinicFacade::login(const std::string&, const std::string&) {
  return {};
}
std::optional<auth::User> ClinicFacade::verifyToken(const std::string&) const {
  return std::nullopt;
}
std::vector<auth::User> ClinicFacade::listUsers() const {
  return {};
}
patients::Patient ClinicFacade::createPatient(const patients::Patient&) {
  return {};
}
std::optional<patients::Patient> ClinicFacade::getPatient(int) const {
  return std::nullopt;
}
std::vector<patients::Patient> ClinicFacade::listPatients(const std::string&) const {
  return {};
}
patients::Patient ClinicFacade::updatePatient(int, const patients::Patient&) {
  return {};
}
bool ClinicFacade::deletePatient(int) {
  return false;
}
doctors::Doctor ClinicFacade::createDoctor(const doctors::Doctor&) {
  return {};
}
std::optional<doctors::Doctor> ClinicFacade::getDoctor(int) const {
  return std::nullopt;
}
std::vector<doctors::Doctor> ClinicFacade::listDoctors(const std::string&) const {
  return {};
}
doctors::Doctor ClinicFacade::updateDoctor(int, const doctors::Doctor&) {
  return {};
}
bool ClinicFacade::deleteDoctor(int) {
  return false;
}
doctors::DoctorSchedule ClinicFacade::addDoctorSchedule(int, const doctors::DoctorSchedule&) {
  return {};
}
std::vector<doctors::DoctorSchedule> ClinicFacade::getDoctorSchedules(int) const {
  return {};
}
bool ClinicFacade::removeDoctorSchedule(int, int) {
  return false;
}
appointments::Appointment ClinicFacade::bookAppointment(const appointments::Appointment&) {
  return {};
}
appointments::Appointment ClinicFacade::rescheduleAppointment(int, const std::string&,
                                                              const std::string&,
                                                              const std::string&) {
  return {};
}
appointments::Appointment ClinicFacade::cancelAppointment(int, const std::string&) {
  return {};
}
appointments::Appointment ClinicFacade::completeAppointment(int) {
  return {};
}
std::optional<appointments::Appointment> ClinicFacade::getAppointment(int) const {
  return std::nullopt;
}
std::vector<appointments::Appointment> ClinicFacade::listAppointments(std::optional<int>,
                                                                      std::optional<int>,
                                                                      const std::string&,
                                                                      const std::string&) const {
  return {};
}
billing::Invoice ClinicFacade::generateInvoice(int, const std::string&, double) {
  return {};
}
billing::Payment ClinicFacade::payInvoice(int, const std::string&, const std::string&) {
  return {};
}
std::optional<billing::Invoice> ClinicFacade::getInvoice(int) const {
  return std::nullopt;
}
std::vector<billing::Invoice> ClinicFacade::listInvoices(std::optional<int>,
                                                         const std::string&) const {
  return {};
}
std::vector<billing::Payment> ClinicFacade::listPayments(int) const {
  return {};
}
notifications::NotificationLog ClinicFacade::sendNotification(const std::string&,
                                                              const std::string&,
                                                              const std::string&,
                                                              const std::string&) {
  return {};
}
std::vector<notifications::NotificationLog> ClinicFacade::listNotifications(
    const std::string&) const {
  return {};
}
std::vector<std::string> ClinicFacade::auditHistory() const {
  return {};
}
reports::RevenueReport ClinicFacade::getRevenueReport(const std::string&,
                                                      const std::string&) const {
  return {};
}
reports::AppointmentReport ClinicFacade::getAppointmentReport(const std::string&,
                                                              const std::string&) const {
  return {};
}
reports::ClinicSummaryReport ClinicFacade::getSummaryReport() const {
  return {};
}

}  // namespace clinic::facade
