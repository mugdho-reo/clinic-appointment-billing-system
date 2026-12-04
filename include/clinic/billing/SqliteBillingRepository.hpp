#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/billing/Billing.hpp"
#include "clinic/core/Database.hpp"

namespace clinic::billing {

class SqliteBillingRepository : public IBillingRepository {
 public:
  explicit SqliteBillingRepository(core::Database& db);

  Invoice createInvoice(const Invoice& invoice) override;
  std::optional<Invoice> findInvoiceById(int id) const override;
  std::vector<Invoice> findAllInvoices(std::optional<int> patient_id,
                                       const std::string& status) const override;
  bool updateInvoiceStatus(int id, const std::string& status) override;
  Payment createPayment(const Payment& payment) override;
  std::vector<Payment> findPaymentsByInvoice(int invoice_id) const override;

 private:
  core::Database& db_;
};

}  // namespace clinic::billing
