#pragma once

#include <string>

#include "clinic/appointments/Appointment.hpp"
#include "clinic/billing/Billing.hpp"
#include "clinic/doctors/Doctor.hpp"
#include "clinic/patients/Patient.hpp"

namespace clinic::reports {

struct RevenueReport {
  double totalBilled = 0.0;
  double totalCollected = 0.0;
  double totalDiscounts = 0.0;
  int paidInvoices = 0;
  int unpaidInvoices = 0;
};

struct AppointmentReport {
  int total = 0;
  int scheduled = 0;
  int completed = 0;
  int cancelled = 0;
};

struct ClinicSummaryReport {
  int patientCount = 0;
  int doctorCount = 0;
  AppointmentReport appointments;
  RevenueReport revenue;
};

class ReportService {
 public:
  ReportService(billing::IBillingRepository& billing_repo,
                appointments::IAppointmentRepository& appt_repo,
                patients::IPatientRepository& patient_repo,
                doctors::IDoctorRepository& doctor_repo);

  RevenueReport getRevenueReport(const std::string& from_date = "",
                                 const std::string& to_date = "") const;
  AppointmentReport getAppointmentReport(const std::string& from_date = "",
                                         const std::string& to_date = "") const;
  ClinicSummaryReport getSummaryReport() const;

 private:
  billing::IBillingRepository& billing_repo_;
  appointments::IAppointmentRepository& appt_repo_;
  patients::IPatientRepository& patient_repo_;
  doctors::IDoctorRepository& doctor_repo_;
};

}  // namespace clinic::reports
