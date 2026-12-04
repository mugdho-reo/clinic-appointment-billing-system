#pragma once

#include <string>

namespace clinic::billing {

struct GatewayReceipt {
  bool approved = false;
  std::string authCode;
  std::string errorReason;
};

/**
 * @brief Simulated third-party card processor (Adaptee).
 */
class ExternalPaymentProcessor {
 public:
  virtual ~ExternalPaymentProcessor() = default;
  virtual GatewayReceipt chargeCard(long amount_cents, const std::string& token);
};

struct PaymentResult {
  bool success = false;
  std::string transactionRef;
  std::string message;
};

class IPaymentGateway {
 public:
  virtual ~IPaymentGateway() = default;
  virtual PaymentResult charge(double amount, const std::string& method,
                               const std::string& token) = 0;
};

/**
 * @brief Adapter adapting ExternalPaymentProcessor to IPaymentGateway.
 */
class PaymentGatewayAdapter : public IPaymentGateway {
 public:
  explicit PaymentGatewayAdapter(ExternalPaymentProcessor& processor);

  PaymentResult charge(double amount, const std::string& method, const std::string& token) override;

 private:
  ExternalPaymentProcessor& processor_;
};

}  // namespace clinic::billing
