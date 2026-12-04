#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <stdexcept>

#include "clinic/billing/BillingService.hpp"
#include "clinic/billing/DiscountStrategy.hpp"
#include "clinic/billing/PaymentGateway.hpp"

namespace {

using clinic::appointments::Appointment;
using clinic::appointments::IAppointmentRepository;
using clinic::billing::BillingService;
using clinic::billing::DiscountStrategyFactory;
using clinic::billing::ExternalPaymentProcessor;
using clinic::billing::GatewayReceipt;
using clinic::billing::IBillingRepository;
using clinic::billing::Invoice;
using clinic::billing::IPaymentGateway;
using clinic::billing::Payment;
using clinic::billing::PaymentGatewayAdapter;
using clinic::billing::PaymentResult;
using clinic::core::IClock;
using clinic::doctors::Doctor;
using clinic::doctors::DoctorSchedule;
using clinic::doctors::IDoctorRepository;
using clinic::patients::IPatientRepository;
using clinic::patients::Patient;
using testing::_;
using testing::Return;

class MockExternalProcessor : public ExternalPaymentProcessor {
 public:
  MOCK_METHOD(GatewayReceipt, chargeCard, (long amount_cents, const std::string& token),
              (override));
};

class MockPaymentGateway : public IPaymentGateway {
 public:
  MOCK_METHOD(PaymentResult, charge,
              (double amount, const std::string& method, const std::string& token), (override));
};

class MockBillingRepo : public IBillingRepository {
 public:
  MOCK_METHOD(Invoice, createInvoice, (const Invoice& invoice), (override));
  MOCK_METHOD(std::optional<Invoice>, findInvoiceById, (int id), (const, override));
  MOCK_METHOD(std::vector<Invoice>, findAllInvoices,
              (std::optional<int> patient_id, const std::string& status), (const, override));
  MOCK_METHOD(bool, updateInvoiceStatus, (int id, const std::string& status), (override));
  MOCK_METHOD(Payment, createPayment, (const Payment& payment), (override));
  MOCK_METHOD(std::vector<Payment>, findPaymentsByInvoice, (int invoice_id), (const, override));
};

class MockApptRepo : public IAppointmentRepository {
 public:
  MOCK_METHOD(Appointment, create, (const Appointment& entity), (override));
  MOCK_METHOD(std::optional<Appointment>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Appointment>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Appointment& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Appointment>, findByDoctorAndDate,
              (int doctor_id, const std::string& date), (const, override));
  MOCK_METHOD(std::vector<Appointment>, findFiltered,
              (std::optional<int> patient_id, std::optional<int> doctor_id, const std::string& date,
               const std::string& status),
              (const, override));
};

class MockPatRepo : public IPatientRepository {
 public:
  MOCK_METHOD(Patient, create, (const Patient& entity), (override));
  MOCK_METHOD(std::optional<Patient>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Patient>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Patient& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Patient>, searchByNameOrPhone, (const std::string& query),
              (const, override));
};

class MockDocRepo : public IDoctorRepository {
 public:
  MOCK_METHOD(Doctor, create, (const Doctor& entity), (override));
  MOCK_METHOD(std::optional<Doctor>, findById, (int id), (const, override));
  MOCK_METHOD(std::vector<Doctor>, findAll, (), (const, override));
  MOCK_METHOD(bool, update, (const Doctor& entity), (override));
  MOCK_METHOD(bool, remove, (int id), (override));
  MOCK_METHOD(std::vector<Doctor>, findBySpecialty, (const std::string& specialty),
              (const, override));
  MOCK_METHOD(DoctorSchedule, addSchedule, (const DoctorSchedule& schedule), (override));
  MOCK_METHOD(std::vector<DoctorSchedule>, getSchedules, (int doctor_id), (const, override));
  MOCK_METHOD(bool, removeSchedule, (int doctor_id, int schedule_id), (override));
};

class MockClock : public IClock {
 public:
  MOCK_METHOD(std::string, nowIso, (), (const, override));
  MOCK_METHOD(std::string, todayDate, (), (const, override));
  MOCK_METHOD(int, dayOfWeek, (const std::string& date), (const, override));
};

TEST(DiscountStrategyTest, ComputesNoneSeniorInsuranceAndLoyaltyDiscounts) {
  Patient senior{1, "Elder", "017", "e@m.com", "1960-01-01", "", 1, ""};
  Patient insured{2, "Insured", "017", "i@m.com", "1990-01-01", "INS-100", 1, ""};
  Patient loyal{3, "Loyal", "017", "l@m.com", "1990-01-01", "", 6, ""};

  auto none = DiscountStrategyFactory::create("none");
  auto sen = DiscountStrategyFactory::create("senior", 2026);
  auto ins = DiscountStrategyFactory::create("insurance");
  auto loy = DiscountStrategyFactory::create("loyalty");

  ASSERT_NE(none, nullptr);
  EXPECT_DOUBLE_EQ(none->computeDiscount(1000.0, senior), 0.0);
  EXPECT_DOUBLE_EQ(sen->computeDiscount(1000.0, senior), 200.0);
  EXPECT_DOUBLE_EQ(sen->computeDiscount(1000.0, loyal), 0.0);
  EXPECT_DOUBLE_EQ(ins->computeDiscount(1000.0, insured), 300.0);
  EXPECT_DOUBLE_EQ(ins->computeDiscount(1000.0, loyal), 0.0);
  EXPECT_DOUBLE_EQ(loy->computeDiscount(1000.0, loyal), 150.0);
  EXPECT_DOUBLE_EQ(loy->computeDiscount(1000.0, senior), 0.0);
  EXPECT_THROW(DiscountStrategyFactory::create("vip"), std::invalid_argument);
}

TEST(PaymentGatewayAdapterTest, AdaptsExternalCardProcessorAndHandlesCash) {
  MockExternalProcessor proc;
  PaymentGatewayAdapter adapter(proc);

  EXPECT_CALL(proc, chargeCard(12050, "tok_ok"))
      .WillOnce(Return(GatewayReceipt{true, "AUTH-123", ""}));
  auto res = adapter.charge(120.50, "card", "tok_ok");
  EXPECT_TRUE(res.success);
  EXPECT_EQ(res.transactionRef, "AUTH-123");

  EXPECT_CALL(proc, chargeCard(5000, "tok_bad"))
      .WillOnce(Return(GatewayReceipt{false, "", "Insufficient funds"}));
  auto declined = adapter.charge(50.00, "online", "tok_bad");
  EXPECT_FALSE(declined.success);
  EXPECT_EQ(declined.message, "Insufficient funds");

  auto cash = adapter.charge(200.00, "cash", "");
  EXPECT_TRUE(cash.success);
}

TEST(BillingServiceTest, GeneratesInvoiceWithDiscountAndProcessesPayment) {
  MockBillingRepo billing_repo;
  MockApptRepo appt_repo;
  MockPatRepo pat_repo;
  MockDocRepo doc_repo;
  MockPaymentGateway gateway;
  MockClock clock;

  BillingService service(billing_repo, appt_repo, pat_repo, doc_repo, gateway, clock);

  Appointment appt{10, 1, 2, "2026-12-10", "10:00", "10:30", "completed", ""};
  Patient pat{1, "Insured", "017", "i@m.com", "1990-01-01", "INS-42", 2, "2026-01-01"};
  Doctor doc{2, "Dr. Bob", "Cardiology", 1000.0, "018", "b@c.com"};

  EXPECT_CALL(appt_repo, findById(10)).WillOnce(Return(appt));
  EXPECT_CALL(pat_repo, findById(1)).WillOnce(Return(pat));
  EXPECT_CALL(doc_repo, findById(2)).WillOnce(Return(doc));
  EXPECT_CALL(clock, nowIso()).WillOnce(Return("2026-12-10T11:00:00Z"));
  EXPECT_CALL(billing_repo, createInvoice(_)).WillOnce([](const Invoice& inv) {
    Invoice out = inv;
    out.id = 77;
    return out;
  });

  Invoice inv = service.generateInvoice(10, "insurance", 200.0);
  EXPECT_EQ(inv.id, 77);
  EXPECT_DOUBLE_EQ(inv.subtotal, 1200.0);
  EXPECT_DOUBLE_EQ(inv.discountAmount, 360.0);
  EXPECT_DOUBLE_EQ(inv.totalAmount, 840.0);
  EXPECT_EQ(inv.status, "unpaid");

  EXPECT_CALL(billing_repo, findInvoiceById(77)).WillOnce(Return(inv));
  EXPECT_CALL(gateway, charge(840.0, "card", "tok_visa"))
      .WillOnce(Return(PaymentResult{true, "TXN-77", "Approved"}));
  EXPECT_CALL(clock, nowIso()).WillOnce(Return("2026-12-10T11:05:00Z"));
  EXPECT_CALL(billing_repo, createPayment(_)).WillOnce([](const Payment& p) {
    Payment out = p;
    out.id = 90;
    return out;
  });
  EXPECT_CALL(billing_repo, updateInvoiceStatus(77, "paid")).WillOnce(Return(true));

  Payment paid = service.payInvoice(77, "card", "tok_visa");
  EXPECT_EQ(paid.id, 90);
  EXPECT_EQ(paid.status, "succeeded");
  EXPECT_EQ(paid.transactionRef, "TXN-77");
}

}  // namespace
