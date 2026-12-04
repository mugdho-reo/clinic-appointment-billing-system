#include "clinic/reports/ReportService.hpp"

namespace clinic::reports {

namespace {
bool inDateRange(const std::string& value, const std::string& from_date,
                 const std::string& to_date) {
  const std::string date_part = value.size() >= 10 ? value.substr(0, 10) : value;
  if (!from_date.empty() && date_part < from_date) {
    return false;
  }
  if (!to_date.empty() && date_part > to_date) {
    return false;
  }
  return true;
}
}  // namespace

ReportService::ReportService(billing::IBillingRepository& billing_repo,
                             appointments::IAppointmentRepository& appt_repo,
                             patients::IPatientRepository& patient_repo,
                             doctors::IDoctorRepository& doctor_repo)
    : billing_repo_(billing_repo),
      appt_repo_(appt_repo),
      patient_repo_(patient_repo),
      doctor_repo_(doctor_repo) {}

RevenueReport ReportService::getRevenueReport(const std::string& from_date,
                                              const std::string& to_date) const {
  RevenueReport report;
  for (const auto& inv : billing_repo_.findAllInvoices(std::nullopt, "")) {
    if (!inDateRange(inv.createdAt, from_date, to_date)) {
      continue;
    }
    report.totalBilled += inv.totalAmount;
    report.totalDiscounts += inv.discountAmount;
    if (inv.status == "paid") {
      report.totalCollected += inv.totalAmount;
      report.paidInvoices += 1;
    } else if (inv.status == "unpaid") {
      report.unpaidInvoices += 1;
    }
  }
  return report;
}

AppointmentReport ReportService::getAppointmentReport(const std::string& from_date,
                                                      const std::string& to_date) const {
  AppointmentReport report;
  for (const auto& appt : appt_repo_.findAll()) {
    if (!inDateRange(appt.date, from_date, to_date)) {
      continue;
    }
    report.total += 1;
    if (appt.status == "scheduled") {
      report.scheduled += 1;
    } else if (appt.status == "completed") {
      report.completed += 1;
    } else if (appt.status == "cancelled") {
      report.cancelled += 1;
    }
  }
  return report;
}

ClinicSummaryReport ReportService::getSummaryReport() const {
  ClinicSummaryReport summary;
  summary.patientCount = static_cast<int>(patient_repo_.findAll().size());
  summary.doctorCount = static_cast<int>(doctor_repo_.findAll().size());
  summary.appointments = getAppointmentReport();
  summary.revenue = getRevenueReport();
  return summary;
}

}  // namespace clinic::reports
