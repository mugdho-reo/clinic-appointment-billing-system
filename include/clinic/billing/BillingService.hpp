#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/appointments/Appointment.hpp"
#include "clinic/billing/Billing.hpp"
#include "clinic/billing/PaymentGateway.hpp"
#include "clinic/core/IClock.hpp"
#include "clinic/doctors/Doctor.hpp"
#include "clinic/patients/Patient.hpp"

namespace clinic::billing {

class BillingService {
 public:
  BillingService(IBillingRepository& billing_repo, appointments::IAppointmentRepository& appt_repo,
                 patients::IPatientRepository& patient_repo,
                 doctors::IDoctorRepository& doctor_repo, IPaymentGateway& gateway,
                 const core::IClock& clock);

  Invoice generateInvoice(int appointment_id, const std::string& discount_type = "none",
                          double extra_charges = 0.0);
  Payment payInvoice(int invoice_id, const std::string& method,
                     const std::string& card_token = "tok_demo");
  std::optional<Invoice> getInvoice(int id) const;
  std::vector<Invoice> listInvoices(std::optional<int> patient_id = std::nullopt,
                                    const std::string& status = "") const;
  std::vector<Payment> listPayments(int invoice_id) const;

 private:
  IBillingRepository& billing_repo_;
  appointments::IAppointmentRepository& appt_repo_;
  patients::IPatientRepository& patient_repo_;
  doctors::IDoctorRepository& doctor_repo_;
  IPaymentGateway& gateway_;
  const core::IClock& clock_;
};

}  // namespace clinic::billing
