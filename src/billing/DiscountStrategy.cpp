#include "clinic/billing/DiscountStrategy.hpp"

namespace clinic::billing {

double NoneDiscountStrategy::computeDiscount(double, const patients::Patient&) const {
  return 0.0;
}
SeniorDiscountStrategy::SeniorDiscountStrategy(int reference_year)
    : reference_year_(reference_year) {}
double SeniorDiscountStrategy::computeDiscount(double, const patients::Patient&) const {
  return 0.0;
}
double InsuranceDiscountStrategy::computeDiscount(double, const patients::Patient&) const {
  return 0.0;
}
double LoyaltyDiscountStrategy::computeDiscount(double, const patients::Patient&) const {
  return 0.0;
}
std::unique_ptr<IDiscountStrategy> DiscountStrategyFactory::create(const std::string&, int) {
  return nullptr;
}

}  // namespace clinic::billing
