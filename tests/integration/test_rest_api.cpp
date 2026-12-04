#include <gtest/gtest.h>
#include <httplib.h>

#include <nlohmann/json.hpp>
#include <string>

#include "clinic/api/RestServer.hpp"
#include "clinic/facade/ClinicFacade.hpp"

namespace {

using clinic::api::RestServer;
using clinic::facade::ClinicFacade;
using nlohmann::json;

TEST(RestApiIntegrationTest, HealthDocsAndFullClinicWorkflow) {
  ClinicFacade facade(":memory:");
  RestServer server(facade, "web", "api/openapi.yaml");
  server.startAsync("127.0.0.1", 0);
  ASSERT_GT(server.port(), 0);

  httplib::Client cli("127.0.0.1", server.port());

  // Health & Swagger UI
  auto health = cli.Get("/api/health");
  ASSERT_TRUE(health);
  EXPECT_EQ(health->status, 200);
  EXPECT_EQ(json::parse(health->body)["status"], "ok");

  auto docs = cli.Get("/docs");
  ASSERT_TRUE(docs);
  EXPECT_EQ(docs->status, 200);
  EXPECT_NE(docs->body.find("SwaggerUIBundle"), std::string::npos);

  // Unauthenticated access should return 401
  auto unauth = cli.Get("/api/patients");
  ASSERT_TRUE(unauth);
  EXPECT_EQ(unauth->status, 401);

  // Register & Login
  auto reg = cli.Post("/api/auth/register",
                      json{{"username", "admin1"},
                           {"password", "secret123"},
                           {"role", "admin"},
                           {"fullName", "Admin One"}}
                          .dump(),
                      "application/json");
  ASSERT_TRUE(reg);
  EXPECT_EQ(reg->status, 201);

  auto login =
      cli.Post("/api/auth/login", json{{"username", "admin1"}, {"password", "secret123"}}.dump(),
               "application/json");
  ASSERT_TRUE(login);
  EXPECT_EQ(login->status, 200);
  const std::string token = json::parse(login->body)["token"];
  httplib::Headers auth_hdr = {{"Authorization", "Bearer " + token}};

  // Patients CRUD
  auto p_res = cli.Post("/api/patients", auth_hdr,
                        json{{"name", "Nadia Islam"},
                             {"phone", "01711223344"},
                             {"email", "nadia@mail.com"},
                             {"dateOfBirth", "1960-05-01"},
                             {"insuranceId", "INS-55"}}
                            .dump(),
                        "application/json");
  ASSERT_TRUE(p_res);
  EXPECT_EQ(p_res->status, 201);
  const int patient_id = json::parse(p_res->body)["id"];

  // Doctors & Schedules
  auto d_res = cli.Post("/api/doctors", auth_hdr,
                        json{{"name", "Dr. Rahman"},
                             {"specialty", "Cardiology"},
                             {"consultationFee", 1000.0},
                             {"phone", "01811"},
                             {"email", "rahman@clinic.com"}}
                            .dump(),
                        "application/json");
  ASSERT_TRUE(d_res);
  EXPECT_EQ(d_res->status, 201);
  const int doctor_id = json::parse(d_res->body)["id"];

  auto s_res = cli.Post(
      "/api/doctors/" + std::to_string(doctor_id) + "/schedules", auth_hdr,
      json{{"dayOfWeek", 4}, {"startTime", "09:00"}, {"endTime", "17:00"}, {"slotMinutes", 30}}
          .dump(),
      "application/json");
  ASSERT_TRUE(s_res);
  EXPECT_EQ(s_res->status, 201);

  // Appointment booking + 409 Conflict
  auto a_res = cli.Post("/api/appointments", auth_hdr,
                        json{{"patientId", patient_id},
                             {"doctorId", doctor_id},
                             {"date", "2026-12-10"},
                             {"startTime", "10:00"},
                             {"endTime", "10:30"},
                             {"notes", "Checkup"}}
                            .dump(),
                        "application/json");
  ASSERT_TRUE(a_res);
  EXPECT_EQ(a_res->status, 201);
  const int appt_id = json::parse(a_res->body)["id"];

  auto conflict_res = cli.Post("/api/appointments", auth_hdr,
                               json{{"patientId", patient_id},
                                    {"doctorId", doctor_id},
                                    {"date", "2026-12-10"},
                                    {"startTime", "10:15"},
                                    {"endTime", "10:45"}}
                                   .dump(),
                               "application/json");
  ASSERT_TRUE(conflict_res);
  EXPECT_EQ(conflict_res->status, 409);

  // Billing & Payment
  auto inv_res = cli.Post(
      "/api/invoices", auth_hdr,
      json{{"appointmentId", appt_id}, {"discountType", "insurance"}, {"extraCharges", 0.0}}.dump(),
      "application/json");
  ASSERT_TRUE(inv_res);
  EXPECT_EQ(inv_res->status, 201);
  auto inv_json = json::parse(inv_res->body);
  EXPECT_DOUBLE_EQ(inv_json["totalAmount"].get<double>(), 700.0);
  const int inv_id = inv_json["id"];

  auto pay_res =
      cli.Post("/api/invoices/" + std::to_string(inv_id) + "/pay", auth_hdr,
               json{{"method", "card"}, {"cardToken", "tok_visa"}}.dump(), "application/json");
  ASSERT_TRUE(pay_res);
  EXPECT_EQ(pay_res->status, 200);
  EXPECT_EQ(json::parse(pay_res->body)["status"], "succeeded");

  // Reports Summary
  auto rep_res = cli.Get("/api/reports/summary", auth_hdr);
  ASSERT_TRUE(rep_res);
  EXPECT_EQ(rep_res->status, 200);
  auto rep_json = json::parse(rep_res->body);
  EXPECT_EQ(rep_json["patientCount"], 1);
  EXPECT_EQ(rep_json["doctorCount"], 1);
  EXPECT_DOUBLE_EQ(rep_json["revenue"]["totalCollected"].get<double>(), 700.0);

  server.stop();
}

}  // namespace
