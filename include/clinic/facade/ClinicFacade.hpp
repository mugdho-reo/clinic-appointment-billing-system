#pragma once

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "clinic/appointments/AppointmentService.hpp"
#include "clinic/appointments/SqliteAppointmentRepository.hpp"
#include "clinic/auth/AuthService.hpp"
#include "clinic/auth/SqliteUserRepository.hpp"
#include "clinic/billing/BillingService.hpp"
#include "clinic/billing/PaymentGateway.hpp"
#include "clinic/billing/SqliteBillingRepository.hpp"
#include "clinic/core/Database.hpp"
#include "clinic/core/IClock.hpp"
#include "clinic/doctors/DoctorService.hpp"
#include "clinic/doctors/SqliteDoctorRepository.hpp"
#include "clinic/notifications/AppointmentEvents.hpp"
#include "clinic/notifications/AuditLogger.hpp"
#include "clinic/notifications/NotificationService.hpp"
#include "clinic/notifications/SqliteNotificationRepository.hpp"
#include "clinic/patients/PatientService.hpp"
#include "clinic/patients/SqlitePatientRepository.hpp"
#include "clinic/reports/ReportService.hpp"

namespace clinic::facade {

/**
 * @brief Facade unifying all 7 clinic modules for the REST API layer.
 */
class ClinicFacade {
 public:
  explicit ClinicFacade(const std::string& db_path = ":memory:");

  // Auth
  auth::User registerUser(const std::string& username, const std::string& password,
                          const std::string& role, const std::string& full_name);
  auth::AuthSession login(const std::string& username, const std::string& password);
  std::optional<auth::User> verifyToken(const std::string& token) const;
  std::vector<auth::User> listUsers() const;

  // Patients
  patients::Patient createPatient(const patients::Patient& input);
  std::optional<patients::Patient> getPatient(int id) const;
  std::vector<patients::Patient> listPatients(const std::string& query = "") const;
  patients::Patient updatePatient(int id, const patients::Patient& input);
  bool deletePatient(int id);

  // Doctors & Schedules
  doctors::Doctor createDoctor(const doctors::Doctor& input);
  std::optional<doctors::Doctor> getDoctor(int id) const;
  std::vector<doctors::Doctor> listDoctors(const std::string& specialty = "") const;
  doctors::Doctor updateDoctor(int id, const doctors::Doctor& input);
  bool deleteDoctor(int id);
  doctors::DoctorSchedule addDoctorSchedule(int doctor_id, const doctors::DoctorSchedule& input);
  std::vector<doctors::DoctorSchedule> getDoctorSchedules(int doctor_id) const;
  bool removeDoctorSchedule(int doctor_id, int schedule_id);

  // Appointments
  appointments::Appointment bookAppointment(const appointments::Appointment& input);
  appointments::Appointment rescheduleAppointment(int id, const std::string& date,
                                                  const std::string& start_time,
                                                  const std::string& end_time);
  appointments::Appointment cancelAppointment(int id, const std::string& reason = "");
  appointments::Appointment completeAppointment(int id);
  std::optional<appointments::Appointment> getAppointment(int id) const;
  std::vector<appointments::Appointment> listAppointments(
      std::optional<int> patient_id = std::nullopt, std::optional<int> doctor_id = std::nullopt,
      const std::string& date = "", const std::string& status = "") const;

  // Billing & Payments
  billing::Invoice generateInvoice(int appointment_id, const std::string& discount_type = "none",
                                   double extra_charges = 0.0);
  billing::Payment payInvoice(int invoice_id, const std::string& method,
                              const std::string& card_token = "tok_demo");
  std::optional<billing::Invoice> getInvoice(int id) const;
  std::vector<billing::Invoice> listInvoices(std::optional<int> patient_id = std::nullopt,
                                             const std::string& status = "") const;
  std::vector<billing::Payment> listPayments(int invoice_id) const;

  // Notifications
  notifications::NotificationLog sendNotification(const std::string& channel,
                                                  const std::string& recipient,
                                                  const std::string& subject,
                                                  const std::string& message);
  std::vector<notifications::NotificationLog> listNotifications(
      const std::string& recipient = "") const;
  std::vector<std::string> auditHistory() const;

  // Reports
  reports::RevenueReport getRevenueReport(const std::string& from_date = "",
                                          const std::string& to_date = "") const;
  reports::AppointmentReport getAppointmentReport(const std::string& from_date = "",
                                                  const std::string& to_date = "") const;
  reports::ClinicSummaryReport getSummaryReport() const;

 private:
  core::Database db_;
  core::SystemClock clock_;

  auth::SqliteUserRepository user_repo_;
  patients::SqlitePatientRepository patient_repo_;
  doctors::SqliteDoctorRepository doctor_repo_;
  notifications::SqliteNotificationRepository notification_repo_;
  appointments::SqliteAppointmentRepository appointment_repo_;
  billing::SqliteBillingRepository billing_repo_;

  notifications::AppointmentEvents events_;
  notifications::AuditLogger audit_logger_;
  notifications::NotificationService notification_service_;

  billing::ExternalPaymentProcessor external_processor_;
  billing::PaymentGatewayAdapter payment_gateway_;

  auth::AuthService auth_service_;
  patients::PatientService patient_service_;
  doctors::DoctorService doctor_service_;
  appointments::AppointmentService appointment_service_;
  billing::BillingService billing_service_;
  reports::ReportService report_service_;
};

}  // namespace clinic::facade
