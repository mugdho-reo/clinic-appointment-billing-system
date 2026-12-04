#pragma once

#include <optional>
#include <string>
#include <vector>

namespace clinic::billing {

struct Invoice {
  int id = 0;
  int appointmentId = 0;
  int patientId = 0;
  double subtotal = 0.0;
  double discountAmount = 0.0;
  double totalAmount = 0.0;
  std::string discountType = "none";
  std::string status = "unpaid";
  std::string createdAt;
};

struct Payment {
  int id = 0;
  int invoiceId = 0;
  double amount = 0.0;
  std::string method;
  std::string transactionRef;
  std::string status;
  std::string paidAt;
};

class IBillingRepository {
 public:
  virtual ~IBillingRepository() = default;
  virtual Invoice createInvoice(const Invoice& invoice) = 0;
  virtual std::optional<Invoice> findInvoiceById(int id) const = 0;
  virtual std::vector<Invoice> findAllInvoices(std::optional<int> patient_id,
                                               const std::string& status) const = 0;
  virtual bool updateInvoiceStatus(int id, const std::string& status) = 0;
  virtual Payment createPayment(const Payment& payment) = 0;
  virtual std::vector<Payment> findPaymentsByInvoice(int invoice_id) const = 0;
};

}  // namespace clinic::billing
