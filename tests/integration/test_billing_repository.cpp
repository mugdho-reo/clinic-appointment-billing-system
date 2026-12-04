#include <gtest/gtest.h>

#include "clinic/appointments/SqliteAppointmentRepository.hpp"
#include "clinic/billing/SqliteBillingRepository.hpp"
#include "clinic/core/Database.hpp"
#include "clinic/doctors/SqliteDoctorRepository.hpp"
#include "clinic/patients/SqlitePatientRepository.hpp"

namespace {

using clinic::appointments::Appointment;
using clinic::appointments::SqliteAppointmentRepository;
using clinic::billing::Invoice;
using clinic::billing::Payment;
using clinic::billing::SqliteBillingRepository;
using clinic::core::Database;
using clinic::doctors::Doctor;
using clinic::doctors::SqliteDoctorRepository;
using clinic::patients::Patient;
using clinic::patients::SqlitePatientRepository;

TEST(BillingRepositoryIntegrationTest, PersistsInvoicesAndPaymentsInMemory) {
  Database db(":memory:");
  SqlitePatientRepository patients(db);
  SqliteDoctorRepository doctors(db);
  SqliteAppointmentRepository appts(db);
  SqliteBillingRepository billing(db);

  Patient p = patients.create({0, "John", "017", "j@m.com", "1990-01-01", "", 0, "2026-12-01"});
  Doctor d = doctors.create({0, "Dr. Smith", "General", 500.0, "018", "s@c.com"});
  Appointment a = appts.create({0, p.id, d.id, "2026-12-10", "09:00", "09:30", "completed", ""});

  Invoice inv =
      billing.createInvoice({0, a.id, p.id, 500.0, 0.0, 500.0, "none", "unpaid", "2026-12-10"});
  EXPECT_GT(inv.id, 0);

  auto found = billing.findInvoiceById(inv.id);
  ASSERT_TRUE(found.has_value());
  EXPECT_DOUBLE_EQ(found->totalAmount, 500.0);

  Payment pay =
      billing.createPayment({0, inv.id, 500.0, "cash", "CASH-1", "succeeded", "2026-12-10"});
  EXPECT_GT(pay.id, 0);
  EXPECT_TRUE(billing.updateInvoiceStatus(inv.id, "paid"));

  auto paid_inv = billing.findInvoiceById(inv.id);
  ASSERT_TRUE(paid_inv.has_value());
  EXPECT_EQ(paid_inv->status, "paid");
  EXPECT_EQ(billing.findPaymentsByInvoice(inv.id).size(), 1u);
}

}  // namespace
