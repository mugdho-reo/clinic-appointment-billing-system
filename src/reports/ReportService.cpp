#include "clinic/reports/ReportService.hpp"

namespace clinic::reports {

ReportService::ReportService(billing::IBillingRepository& billing_repo,
                             appointments::IAppointmentRepository& appt_repo,
                             patients::IPatientRepository& patient_repo,
                             doctors::IDoctorRepository& doctor_repo)
    : billing_repo_(billing_repo),
      appt_repo_(appt_repo),
      patient_repo_(patient_repo),
      doctor_repo_(doctor_repo) {}

RevenueReport ReportService::getRevenueReport(const std::string&, const std::string&) const {
  return {};
}
AppointmentReport ReportService::getAppointmentReport(const std::string&,
                                                      const std::string&) const {
  return {};
}
ClinicSummaryReport ReportService::getSummaryReport() const {
  return {};
}

}  // namespace clinic::reports
