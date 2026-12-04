#include <gtest/gtest.h>

#include "clinic/facade/ClinicFacade.hpp"

namespace {

using clinic::facade::ClinicFacade;

TEST(ClinicFacadeIntegrationTest, ExecutesFullClinicWorkflowInMemory) {
  ClinicFacade facade(":memory:");

  auto admin = facade.registerUser("admin", "secret123", "admin", "Clinic Admin");
  EXPECT_GT(admin.id, 0);
  auto session = facade.login("admin", "secret123");
  EXPECT_TRUE(facade.verifyToken(session.token).has_value());

  auto patient = facade.createPatient(
      {0, "Sarah Khan", "01711", "sarah@mail.com", "1960-01-01", "INS-77", 0, ""});
  auto doctor =
      facade.createDoctor({0, "Dr. Tariq", "Cardiology", 1000.0, "01811", "tariq@clinic.com"});
  facade.addDoctorSchedule(doctor.id, {0, doctor.id, 4, "09:00", "17:00", 30});

  auto appt = facade.bookAppointment(
      {0, patient.id, doctor.id, "2026-12-10", "10:00", "10:30", "scheduled", "Checkup"});
  EXPECT_GT(appt.id, 0);
  EXPECT_FALSE(facade.auditHistory().empty());
  EXPECT_FALSE(facade.listNotifications("sarah@mail.com").empty());

  auto inv = facade.generateInvoice(appt.id, "insurance", 0.0);
  EXPECT_DOUBLE_EQ(inv.totalAmount, 700.0);

  auto payment = facade.payInvoice(inv.id, "card", "tok_visa");
  EXPECT_EQ(payment.status, "succeeded");

  auto summary = facade.getSummaryReport();
  EXPECT_EQ(summary.patientCount, 1);
  EXPECT_EQ(summary.doctorCount, 1);
  EXPECT_EQ(summary.appointments.total, 1);
  EXPECT_DOUBLE_EQ(summary.revenue.totalCollected, 700.0);
}

}  // namespace
