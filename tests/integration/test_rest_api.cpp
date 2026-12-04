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

  // Health, OpenAPI spec & Swagger UI
  auto health = cli.Get("/api/health");
  ASSERT_TRUE(health);
  EXPECT_EQ(health->status, 200);
  EXPECT_EQ(json::parse(health->body)["status"], "ok");

  auto spec = cli.Get("/api/openapi.yaml");
  ASSERT_TRUE(spec);
  EXPECT_EQ(spec->status, 200);
  EXPECT_NE(spec->body.find("openapi: 3.0.3"), std::string::npos);

  auto docs = cli.Get("/docs");
  ASSERT_TRUE(docs);
  EXPECT_EQ(docs->status, 200);
  EXPECT_NE(docs->body.find("SwaggerUIBundle"), std::string::npos);

  // Unauthenticated & invalid token checks
  EXPECT_EQ(cli.Get("/api/patients")->status, 401);
  EXPECT_EQ(cli.Get("/api/auth/me", {{"Authorization", "Bearer bad.token"}})->status, 401);

  // Register admin + receptionist & login
  auto reg = cli.Post("/api/auth/register",
                      json{{"username", "admin1"},
                           {"password", "secret123"},
                           {"role", "admin"},
                           {"fullName", "Admin One"}}
                          .dump(),
                      "application/json");
  ASSERT_TRUE(reg);
  EXPECT_EQ(reg->status, 201);

  EXPECT_EQ(cli.Post("/api/auth/register",
                     json{{"username", "recep1"},
                          {"password", "secret123"},
                          {"role", "receptionist"},
                          {"fullName", "Receptionist"}}
                         .dump(),
                     "application/json")
                ->status,
            201);

  // Duplicate username -> 409, bad login -> 401
  EXPECT_EQ(cli.Post("/api/auth/register",
                     json{{"username", "admin1"},
                          {"password", "secret123"},
                          {"role", "admin"},
                          {"fullName", "Dup"}}
                         .dump(),
                     "application/json")
                ->status,
            409);
  EXPECT_EQ(
      cli.Post("/api/auth/login", json{{"username", "admin1"}, {"password", "wrongpass"}}.dump(),
               "application/json")
          ->status,
      401);

  auto login_admin =
      cli.Post("/api/auth/login", json{{"username", "admin1"}, {"password", "secret123"}}.dump(),
               "application/json");
  ASSERT_EQ(login_admin->status, 200);
  const std::string admin_token = json::parse(login_admin->body)["token"];
  httplib::Headers auth_hdr = {{"Authorization", "Bearer " + admin_token}};

  auto login_recep =
      cli.Post("/api/auth/login", json{{"username", "recep1"}, {"password", "secret123"}}.dump(),
               "application/json");
  const std::string recep_token = json::parse(login_recep->body)["token"];
  httplib::Headers recep_hdr = {{"Authorization", "Bearer " + recep_token}};

  EXPECT_EQ(cli.Get("/api/auth/me", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/users", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/users", recep_hdr)->status, 403);

  // Patients CRUD
  auto p_res = cli.Post("/api/patients", auth_hdr,
                        json{{"name", "Nadia Islam"},
                             {"phone", "01711223344"},
                             {"email", "nadia@mail.com"},
                             {"dateOfBirth", "1960-05-01"},
                             {"insuranceId", "INS-55"}}
                            .dump(),
                        "application/json");
  ASSERT_EQ(p_res->status, 201);
  const int patient_id = json::parse(p_res->body)["id"];

  EXPECT_EQ(cli.Get("/api/patients", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/patients/" + std::to_string(patient_id), auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/patients/9999", auth_hdr)->status, 404);
  EXPECT_EQ(cli.Put("/api/patients/" + std::to_string(patient_id), auth_hdr,
                    json{{"name", "Nadia Rahman"},
                         {"phone", "01711223344"},
                         {"email", "nadia@mail.com"},
                         {"dateOfBirth", "1960-05-01"},
                         {"insuranceId", "INS-55"}}
                        .dump(),
                    "application/json")
                ->status,
            200);

  auto p2_res = cli.Post("/api/patients", auth_hdr,
                         json{{"name", "Temp Patient"},
                              {"phone", "019"},
                              {"email", "t@m.com"},
                              {"dateOfBirth", "1995-01-01"}}
                             .dump(),
                         "application/json");
  const int p2_id = json::parse(p2_res->body)["id"];
  EXPECT_EQ(cli.Delete("/api/patients/" + std::to_string(p2_id), auth_hdr)->status, 204);
  EXPECT_EQ(cli.Delete("/api/patients/" + std::to_string(p2_id), auth_hdr)->status, 404);

  // Doctors & Schedules CRUD
  auto d_res = cli.Post("/api/doctors", auth_hdr,
                        json{{"name", "Dr. Rahman"},
                             {"specialty", "Cardiology"},
                             {"consultationFee", 1000.0},
                             {"phone", "01811"},
                             {"email", "rahman@clinic.com"}}
                            .dump(),
                        "application/json");
  ASSERT_EQ(d_res->status, 201);
  const int doctor_id = json::parse(d_res->body)["id"];

  EXPECT_EQ(cli.Get("/api/doctors", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/doctors/" + std::to_string(doctor_id), auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/doctors/9999", auth_hdr)->status, 404);
  EXPECT_EQ(cli.Put("/api/doctors/" + std::to_string(doctor_id), auth_hdr,
                    json{{"name", "Dr. Rahman"},
                         {"specialty", "Cardiology"},
                         {"consultationFee", 1000.0},
                         {"phone", "01811"},
                         {"email", "rahman@clinic.com"}}
                        .dump(),
                    "application/json")
                ->status,
            200);

  auto s_res = cli.Post(
      "/api/doctors/" + std::to_string(doctor_id) + "/schedules", auth_hdr,
      json{{"dayOfWeek", 4}, {"startTime", "09:00"}, {"endTime", "17:00"}, {"slotMinutes", 30}}
          .dump(),
      "application/json");
  ASSERT_EQ(s_res->status, 201);
  EXPECT_EQ(cli.Get("/api/doctors/" + std::to_string(doctor_id) + "/schedules", auth_hdr)->status,
            200);

  auto s2_res = cli.Post(
      "/api/doctors/" + std::to_string(doctor_id) + "/schedules", auth_hdr,
      json{{"dayOfWeek", 5}, {"startTime", "09:00"}, {"endTime", "12:00"}, {"slotMinutes", 30}}
          .dump(),
      "application/json");
  const int s2_id = json::parse(s2_res->body)["id"];
  EXPECT_EQ(cli.Delete("/api/doctors/" + std::to_string(doctor_id) + "/schedules/" +
                           std::to_string(s2_id),
                       auth_hdr)
                ->status,
            204);

  // Appointments lifecycle + 409 Conflict
  auto a_res = cli.Post("/api/appointments", auth_hdr,
                        json{{"patientId", patient_id},
                             {"doctorId", doctor_id},
                             {"date", "2026-12-10"},
                             {"startTime", "10:00"},
                             {"endTime", "10:30"},
                             {"notes", "Checkup"}}
                            .dump(),
                        "application/json");
  ASSERT_EQ(a_res->status, 201);
  const int appt_id = json::parse(a_res->body)["id"];

  EXPECT_EQ(cli.Get("/api/appointments", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/appointments/" + std::to_string(appt_id), auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/appointments/9999", auth_hdr)->status, 404);
  EXPECT_EQ(
      cli.Patch("/api/appointments/" + std::to_string(appt_id) + "/reschedule", auth_hdr,
                json{{"date", "2026-12-10"}, {"startTime", "10:15"}, {"endTime", "10:45"}}.dump(),
                "application/json")
          ->status,
      200);

  auto conflict_res = cli.Post("/api/appointments", auth_hdr,
                               json{{"patientId", patient_id},
                                    {"doctorId", doctor_id},
                                    {"date", "2026-12-10"},
                                    {"startTime", "10:30"},
                                    {"endTime", "11:00"}}
                                   .dump(),
                               "application/json");
  EXPECT_EQ(conflict_res->status, 409);

  EXPECT_EQ(cli.Patch("/api/appointments/" + std::to_string(appt_id) + "/complete", auth_hdr, "",
                      "application/json")
                ->status,
            200);

  auto a2_res = cli.Post("/api/appointments", auth_hdr,
                         json{{"patientId", patient_id},
                              {"doctorId", doctor_id},
                              {"date", "2026-12-10"},
                              {"startTime", "14:00"},
                              {"endTime", "14:30"}}
                             .dump(),
                         "application/json");
  const int a2_id = json::parse(a2_res->body)["id"];
  EXPECT_EQ(cli.Patch("/api/appointments/" + std::to_string(a2_id) + "/cancel", auth_hdr,
                      json{{"reason", "Rescheduled"}}.dump(), "application/json")
                ->status,
            200);

  // Billing & Payment (declined 402 + succeeded 200)
  auto inv_res = cli.Post(
      "/api/invoices", auth_hdr,
      json{{"appointmentId", appt_id}, {"discountType", "insurance"}, {"extraCharges", 0.0}}.dump(),
      "application/json");
  ASSERT_EQ(inv_res->status, 201);
  auto inv_json = json::parse(inv_res->body);
  EXPECT_DOUBLE_EQ(inv_json["totalAmount"].get<double>(), 700.0);
  const int inv_id = inv_json["id"];

  EXPECT_EQ(cli.Get("/api/invoices", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/invoices/" + std::to_string(inv_id), auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/invoices/9999", auth_hdr)->status, 404);

  EXPECT_EQ(
      cli.Post("/api/invoices/" + std::to_string(inv_id) + "/pay", auth_hdr,
               json{{"method", "card"}, {"cardToken", "tok_decline"}}.dump(), "application/json")
          ->status,
      402);

  auto pay_res =
      cli.Post("/api/invoices/" + std::to_string(inv_id) + "/pay", auth_hdr,
               json{{"method", "card"}, {"cardToken", "tok_visa"}}.dump(), "application/json");
  ASSERT_EQ(pay_res->status, 200);
  EXPECT_EQ(json::parse(pay_res->body)["status"], "succeeded");
  EXPECT_EQ(cli.Get("/api/invoices/" + std::to_string(inv_id) + "/payments", auth_hdr)->status,
            200);

  // Notifications
  EXPECT_EQ(cli.Post("/api/notifications/send", auth_hdr,
                     json{{"channel", "sms"},
                          {"recipient", "01711"},
                          {"subject", "Receipt"},
                          {"message", "Paid 700"}}
                         .dump(),
                     "application/json")
                ->status,
            201);
  EXPECT_EQ(cli.Get("/api/notifications", auth_hdr)->status, 200);

  // Reports
  EXPECT_EQ(cli.Get("/api/reports/revenue", auth_hdr)->status, 200);
  EXPECT_EQ(cli.Get("/api/reports/appointments", auth_hdr)->status, 200);
  auto rep_res = cli.Get("/api/reports/summary", auth_hdr);
  ASSERT_EQ(rep_res->status, 200);
  auto rep_json = json::parse(rep_res->body);
  EXPECT_EQ(rep_json["patientCount"], 1);
  EXPECT_EQ(rep_json["doctorCount"], 1);
  EXPECT_DOUBLE_EQ(rep_json["revenue"]["totalCollected"].get<double>(), 700.0);

  server.stop();
}

}  // namespace
