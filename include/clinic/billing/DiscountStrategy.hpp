#pragma once

#include <memory>
#include <string>

#include "clinic/patients/Patient.hpp"

namespace clinic::billing {

/**
 * @brief Strategy interface for computing invoice discounts.
 */
class IDiscountStrategy {
 public:
  virtual ~IDiscountStrategy() = default;
  virtual std::string name() const = 0;
  virtual double computeDiscount(double subtotal, const patients::Patient& patient) const = 0;
};

class NoneDiscountStrategy : public IDiscountStrategy {
 public:
  std::string name() const override { return "none"; }
  double computeDiscount(double subtotal, const patients::Patient& patient) const override;
};

class SeniorDiscountStrategy : public IDiscountStrategy {
 public:
  explicit SeniorDiscountStrategy(int reference_year = 2026);
  std::string name() const override { return "senior"; }
  double computeDiscount(double subtotal, const patients::Patient& patient) const override;

 private:
  int reference_year_;
};

class InsuranceDiscountStrategy : public IDiscountStrategy {
 public:
  std::string name() const override { return "insurance"; }
  double computeDiscount(double subtotal, const patients::Patient& patient) const override;
};

class LoyaltyDiscountStrategy : public IDiscountStrategy {
 public:
  std::string name() const override { return "loyalty"; }
  double computeDiscount(double subtotal, const patients::Patient& patient) const override;
};

class DiscountStrategyFactory {
 public:
  static std::unique_ptr<IDiscountStrategy> create(const std::string& type,
                                                   int reference_year = 2026);
};

}  // namespace clinic::billing
