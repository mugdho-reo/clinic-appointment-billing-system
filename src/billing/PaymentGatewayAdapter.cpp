#include <cmath>
#include <stdexcept>

#include "clinic/billing/PaymentGateway.hpp"

namespace clinic::billing {

GatewayReceipt ExternalPaymentProcessor::chargeCard(long amount_cents, const std::string& token) {
  if (amount_cents <= 0 || token.empty() || token == "tok_decline") {
    return {false, "", "Card declined"};
  }
  return {true, "AUTH-" + std::to_string(amount_cents), ""};
}

PaymentGatewayAdapter::PaymentGatewayAdapter(ExternalPaymentProcessor& processor)
    : processor_(processor) {}

PaymentResult PaymentGatewayAdapter::charge(double amount, const std::string& method,
                                            const std::string& token) {
  if (amount <= 0.0) {
    throw std::invalid_argument("Payment amount must be positive");
  }
  if (method == "cash") {
    return {true, "CASH-" + std::to_string(static_cast<long>(std::llround(amount * 100.0))),
            "Cash payment recorded"};
  }
  if (method == "card" || method == "online") {
    const long cents = static_cast<long>(std::llround(amount * 100.0));
    const GatewayReceipt receipt = processor_.chargeCard(cents, token);
    if (receipt.approved) {
      return {true, receipt.authCode, "Approved"};
    }
    return {false, "", receipt.errorReason};
  }
  throw std::invalid_argument("Unsupported payment method: " + method);
}

}  // namespace clinic::billing
