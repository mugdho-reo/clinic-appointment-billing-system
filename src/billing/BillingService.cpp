#include "clinic/billing/BillingService.hpp"

namespace clinic::billing {

BillingService::BillingService(IBillingRepository& billing_repo,
                               appointments::IAppointmentRepository& appt_repo,
                               patients::IPatientRepository& patient_repo,
                               doctors::IDoctorRepository& doctor_repo, IPaymentGateway& gateway,
                               const core::IClock& clock)
    : billing_repo_(billing_repo),
      appt_repo_(appt_repo),
      patient_repo_(patient_repo),
      doctor_repo_(doctor_repo),
      gateway_(gateway),
      clock_(clock) {}

Invoice BillingService::generateInvoice(int, const std::string&, double) {
  return {};
}
Payment BillingService::payInvoice(int, const std::string&, const std::string&) {
  return {};
}
std::optional<Invoice> BillingService::getInvoice(int) const {
  return std::nullopt;
}
std::vector<Invoice> BillingService::listInvoices(std::optional<int>, const std::string&) const {
  return {};
}
std::vector<Payment> BillingService::listPayments(int) const {
  return {};
}

}  // namespace clinic::billing
