#include "clinic/billing/PaymentGateway.hpp"

namespace clinic::billing {

GatewayReceipt ExternalPaymentProcessor::chargeCard(long, const std::string&) {
  return {};
}
PaymentGatewayAdapter::PaymentGatewayAdapter(ExternalPaymentProcessor& processor)
    : processor_(processor) {}
PaymentResult PaymentGatewayAdapter::charge(double, const std::string&, const std::string&) {
  return {};
}

}  // namespace clinic::billing
