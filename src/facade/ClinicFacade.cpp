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
      report_service_(billing_repo_, appointment_repo_, patient_repo_, doctor_repo_) {
  events_.subscribe(&notification_service_);
  events_.subscribe(&audit_logger_);
}

auth::User ClinicFacade::registerUser(const std::string& username, const std::string& password,
                                      const std::string& role, const std::string& full_name) {
  return auth_service_.registerUser(username, password, role, full_name);
}

auth::AuthSession ClinicFacade::login(const std::string& username, const std::string& password) {
  return auth_service_.login(username, password);
}

std::optional<auth::User> ClinicFacade::verifyToken(const std::string& token) const {
  return auth_service_.verifyToken(token);
}

std::vector<auth::User> ClinicFacade::listUsers() const {
  return auth_service_.listUsers();
}

patients::Patient ClinicFacade::createPatient(const patients::Patient& input) {
  return patient_service_.createPatient(input);
}

std::optional<patients::Patient> ClinicFacade::getPatient(int id) const {
  return patient_service_.getPatient(id);
}

std::vector<patients::Patient> ClinicFacade::listPatients(const std::string& query) const {
  return patient_service_.listPatients(query);
}

patients::Patient ClinicFacade::updatePatient(int id, const patients::Patient& input) {
  return patient_service_.updatePatient(id, input);
}

bool ClinicFacade::deletePatient(int id) {
  return patient_service_.deletePatient(id);
}

doctors::Doctor ClinicFacade::createDoctor(const doctors::Doctor& input) {
  return doctor_service_.createDoctor(input);
}

std::optional<doctors::Doctor> ClinicFacade::getDoctor(int id) const {
  return doctor_service_.getDoctor(id);
}

std::vector<doctors::Doctor> ClinicFacade::listDoctors(const std::string& specialty) const {
  return doctor_service_.listDoctors(specialty);
}

doctors::Doctor ClinicFacade::updateDoctor(int id, const doctors::Doctor& input) {
  return doctor_service_.updateDoctor(id, input);
}

bool ClinicFacade::deleteDoctor(int id) {
  return doctor_service_.deleteDoctor(id);
}

doctors::DoctorSchedule ClinicFacade::addDoctorSchedule(int doctor_id,
                                                        const doctors::DoctorSchedule& input) {
  return doctor_service_.addSchedule(doctor_id, input);
}

std::vector<doctors::DoctorSchedule> ClinicFacade::getDoctorSchedules(int doctor_id) const {
  return doctor_service_.getSchedules(doctor_id);
}

bool ClinicFacade::removeDoctorSchedule(int doctor_id, int schedule_id) {
  return doctor_service_.removeSchedule(doctor_id, schedule_id);
}

appointments::Appointment ClinicFacade::bookAppointment(const appointments::Appointment& input) {
  return appointment_service_.bookAppointment(input);
}

appointments::Appointment ClinicFacade::rescheduleAppointment(int id, const std::string& date,
                                                              const std::string& start_time,
                                                              const std::string& end_time) {
  return appointment_service_.rescheduleAppointment(id, date, start_time, end_time);
}

appointments::Appointment ClinicFacade::cancelAppointment(int id, const std::string& reason) {
  return appointment_service_.cancelAppointment(id, reason);
}

appointments::Appointment ClinicFacade::completeAppointment(int id) {
  return appointment_service_.completeAppointment(id);
}

std::optional<appointments::Appointment> ClinicFacade::getAppointment(int id) const {
  return appointment_service_.getAppointment(id);
}

std::vector<appointments::Appointment> ClinicFacade::listAppointments(
    std::optional<int> patient_id, std::optional<int> doctor_id, const std::string& date,
    const std::string& status) const {
  return appointment_service_.listAppointments(patient_id, doctor_id, date, status);
}

billing::Invoice ClinicFacade::generateInvoice(int appointment_id, const std::string& discount_type,
                                               double extra_charges) {
  return billing_service_.generateInvoice(appointment_id, discount_type, extra_charges);
}

billing::Payment ClinicFacade::payInvoice(int invoice_id, const std::string& method,
                                          const std::string& card_token) {
  return billing_service_.payInvoice(invoice_id, method, card_token);
}

std::optional<billing::Invoice> ClinicFacade::getInvoice(int id) const {
  return billing_service_.getInvoice(id);
}

std::vector<billing::Invoice> ClinicFacade::listInvoices(std::optional<int> patient_id,
                                                         const std::string& status) const {
  return billing_service_.listInvoices(patient_id, status);
}

std::vector<billing::Payment> ClinicFacade::listPayments(int invoice_id) const {
  return billing_service_.listPayments(invoice_id);
}

notifications::NotificationLog ClinicFacade::sendNotification(const std::string& channel,
                                                              const std::string& recipient,
                                                              const std::string& subject,
                                                              const std::string& message) {
  return notification_service_.sendNotification(channel, recipient, subject, message);
}

std::vector<notifications::NotificationLog> ClinicFacade::listNotifications(
    const std::string& recipient) const {
  return notification_service_.listLogs(recipient);
}

std::vector<std::string> ClinicFacade::auditHistory() const {
  return audit_logger_.history();
}

reports::RevenueReport ClinicFacade::getRevenueReport(const std::string& from_date,
                                                      const std::string& to_date) const {
  return report_service_.getRevenueReport(from_date, to_date);
}

reports::AppointmentReport ClinicFacade::getAppointmentReport(const std::string& from_date,
                                                              const std::string& to_date) const {
  return report_service_.getAppointmentReport(from_date, to_date);
}

reports::ClinicSummaryReport ClinicFacade::getSummaryReport() const {
  return report_service_.getSummaryReport();
}

}  // namespace clinic::facade
