#include "clinic/billing/SqliteBillingRepository.hpp"

namespace clinic::billing {

SqliteBillingRepository::SqliteBillingRepository(core::Database& db) : db_(db) {}
Invoice SqliteBillingRepository::createInvoice(const Invoice&) {
  return {};
}
std::optional<Invoice> SqliteBillingRepository::findInvoiceById(int) const {
  return std::nullopt;
}
std::vector<Invoice> SqliteBillingRepository::findAllInvoices(std::optional<int>,
                                                              const std::string&) const {
  return {};
}
bool SqliteBillingRepository::updateInvoiceStatus(int, const std::string&) {
  return false;
}
Payment SqliteBillingRepository::createPayment(const Payment&) {
  return {};
}
std::vector<Payment> SqliteBillingRepository::findPaymentsByInvoice(int) const {
  return {};
}

}  // namespace clinic::billing
