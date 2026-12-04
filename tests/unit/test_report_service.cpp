#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include "clinic/reports/ReportService.hpp"

namespace {

using clinic::appointments::Appointment;
using clinic::appointments::IAppointmentRepository;
using clinic::billing::IBillingRepository;
using clinic::billing::Invoice;
using clinic::billing::Payment;
using clinic::doctors::Doctor;
using clinic::doctors::DoctorSchedule;
using clinic::doctors::IDoctorRepository;
using clinic::patients::IPatientRepository;
using clinic::patients::Patient;
using clinic::reports::ReportService;
using testing::_;
using testing::Return;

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

TEST(ReportServiceTest, AggregatesRevenueAppointmentsAndSummary) {
  MockBillingRepo billing_repo;
  MockApptRepo appt_repo;
  MockPatRepo pat_repo;
  MockDocRepo doc_repo;

  ReportService service(billing_repo, appt_repo, pat_repo, doc_repo);

  std::vector<Invoice> invoices = {
      {1, 1, 1, 1000.0, 200.0, 800.0, "senior", "paid", "2026-12-05T10:00:00Z"},
      {2, 2, 2, 500.0, 0.0, 500.0, "none", "unpaid", "2026-12-06T10:00:00Z"},
  };
  std::vector<Appointment> appts = {
      {1, 1, 1, "2026-12-05", "10:00", "10:30", "completed", ""},
      {2, 2, 1, "2026-12-06", "11:00", "11:30", "scheduled", ""},
      {3, 1, 1, "2026-12-07", "12:00", "12:30", "cancelled", ""},
  };

  EXPECT_CALL(billing_repo, findAllInvoices(std::optional<int>{}, ""))
      .WillRepeatedly(Return(invoices));
  EXPECT_CALL(appt_repo, findAll()).WillRepeatedly(Return(appts));
  EXPECT_CALL(pat_repo, findAll()).WillOnce(Return(std::vector<Patient>{{}, {}}));
  EXPECT_CALL(doc_repo, findAll()).WillOnce(Return(std::vector<Doctor>{{}}));

  auto summary = service.getSummaryReport();
  EXPECT_EQ(summary.patientCount, 2);
  EXPECT_EQ(summary.doctorCount, 1);
  EXPECT_EQ(summary.appointments.total, 3);
  EXPECT_EQ(summary.appointments.completed, 1);
  EXPECT_EQ(summary.appointments.scheduled, 1);
  EXPECT_EQ(summary.appointments.cancelled, 1);
  EXPECT_DOUBLE_EQ(summary.revenue.totalBilled, 1300.0);
  EXPECT_DOUBLE_EQ(summary.revenue.totalCollected, 800.0);
  EXPECT_DOUBLE_EQ(summary.revenue.totalDiscounts, 200.0);
  EXPECT_EQ(summary.revenue.paidInvoices, 1);
  EXPECT_EQ(summary.revenue.unpaidInvoices, 1);
}

}  // namespace
