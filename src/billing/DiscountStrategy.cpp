#include "clinic/billing/DiscountStrategy.hpp"

#include <stdexcept>

namespace clinic::billing {

double NoneDiscountStrategy::computeDiscount(double, const patients::Patient&) const {
  return 0.0;
}

SeniorDiscountStrategy::SeniorDiscountStrategy(int reference_year)
    : reference_year_(reference_year) {}

double SeniorDiscountStrategy::computeDiscount(double subtotal,
                                               const patients::Patient& patient) const {
  if (patient.dateOfBirth.size() >= 4) {
    try {
      const int birth_year = std::stoi(patient.dateOfBirth.substr(0, 4));
      if (reference_year_ - birth_year >= 60) {
        return subtotal * 0.20;
      }
    } catch (const std::exception&) {
      return 0.0;
    }
  }
  return 0.0;
}

double InsuranceDiscountStrategy::computeDiscount(double subtotal,
                                                  const patients::Patient& patient) const {
  return patient.insuranceId.empty() ? 0.0 : subtotal * 0.30;
}

double LoyaltyDiscountStrategy::computeDiscount(double subtotal,
                                                const patients::Patient& patient) const {
  return patient.visitCount >= 5 ? subtotal * 0.15 : 0.0;
}

std::unique_ptr<IDiscountStrategy> DiscountStrategyFactory::create(const std::string& type,
                                                                   int reference_year) {
  if (type.empty() || type == "none") {
    return std::make_unique<NoneDiscountStrategy>();
  }
  if (type == "senior") {
    return std::make_unique<SeniorDiscountStrategy>(reference_year);
  }
  if (type == "insurance") {
    return std::make_unique<InsuranceDiscountStrategy>();
  }
  if (type == "loyalty") {
    return std::make_unique<LoyaltyDiscountStrategy>();
  }
  throw std::invalid_argument("Unsupported discount strategy: " + type);
}

}  // namespace clinic::billing
