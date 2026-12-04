#include "clinic/billing/BillingService.hpp"

#include <algorithm>
#include <stdexcept>

#include "clinic/billing/DiscountStrategy.hpp"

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

Invoice BillingService::generateInvoice(int appointment_id, const std::string& discount_type,
                                        double extra_charges) {
  if (extra_charges < 0.0) {
    throw std::invalid_argument("Extra charges cannot be negative");
  }
  auto appt = appt_repo_.findById(appointment_id);
  if (!appt.has_value()) {
    throw std::runtime_error("Appointment not found");
  }
  auto patient = patient_repo_.findById(appt->patientId);
  if (!patient.has_value()) {
    throw std::runtime_error("Patient not found");
  }
  auto doctor = doctor_repo_.findById(appt->doctorId);
  if (!doctor.has_value()) {
    throw std::runtime_error("Doctor not found");
  }

  auto strategy = DiscountStrategyFactory::create(discount_type);
  const double subtotal = doctor->consultationFee + extra_charges;
  const double discount =
      std::min(subtotal, std::max(0.0, strategy->computeDiscount(subtotal, *patient)));
  const double total = std::max(0.0, subtotal - discount);

  Invoice inv;
  inv.appointmentId = appointment_id;
  inv.patientId = patient->id;
  inv.subtotal = subtotal;
  inv.discountAmount = discount;
  inv.totalAmount = total;
  inv.discountType = strategy->name();
  inv.status = "unpaid";
  inv.createdAt = clock_.nowIso();
  return billing_repo_.createInvoice(inv);
}

Payment BillingService::payInvoice(int invoice_id, const std::string& method,
                                   const std::string& card_token) {
  auto inv = billing_repo_.findInvoiceById(invoice_id);
  if (!inv.has_value()) {
    throw std::runtime_error("Invoice not found");
  }
  if (inv->status == "paid") {
    throw std::runtime_error("Invoice is already paid");
  }

  const PaymentResult res = gateway_.charge(inv->totalAmount, method, card_token);

  Payment payment;
  payment.invoiceId = invoice_id;
  payment.amount = inv->totalAmount;
  payment.method = method;
  payment.transactionRef = res.transactionRef;
  payment.status = res.success ? "succeeded" : "failed";
  payment.paidAt = clock_.nowIso();

  Payment saved = billing_repo_.createPayment(payment);
  if (res.success) {
    billing_repo_.updateInvoiceStatus(invoice_id, "paid");
  }
  return saved;
}

std::optional<Invoice> BillingService::getInvoice(int id) const {
  return billing_repo_.findInvoiceById(id);
}

std::vector<Invoice> BillingService::listInvoices(std::optional<int> patient_id,
                                                  const std::string& status) const {
  return billing_repo_.findAllInvoices(patient_id, status);
}

std::vector<Payment> BillingService::listPayments(int invoice_id) const {
  return billing_repo_.findPaymentsByInvoice(invoice_id);
}

}  // namespace clinic::billing
