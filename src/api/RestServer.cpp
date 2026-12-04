#include "clinic/api/RestServer.hpp"

#include <httplib.h>

#include <cstdlib>
#include <fstream>
#include <nlohmann/json.hpp>
#include <sstream>
#include <stdexcept>
#include <string>

#include "clinic/core/Logger.hpp"

namespace clinic::api {

using nlohmann::json;

namespace {

void sendJson(httplib::Response& res, int status, const json& body) {
  res.status = status;
  res.set_content(body.dump(), "application/json");
}

void sendError(httplib::Response& res, int status, const std::string& message) {
  sendJson(res, status, json{{"error", message}});
}

int mapExceptionStatus(const std::exception& ex) {
  const std::string msg = ex.what();
  if (dynamic_cast<const std::invalid_argument*>(&ex) != nullptr) {
    return 400;
  }
  if (msg.find("not found") != std::string::npos || msg.find("Not found") != std::string::npos) {
    return 404;
  }
  if (msg.find("conflict") != std::string::npos || msg.find("overlaps") != std::string::npos ||
      msg.find("already exists") != std::string::npos ||
      msg.find("outside doctor") != std::string::npos ||
      msg.find("already paid") != std::string::npos) {
    return 409;
  }
  if (msg.find("Invalid username or password") != std::string::npos) {
    return 401;
  }
  return 400;
}

json userToJson(const auth::User& u) {
  return json{{"id", u.id},
              {"username", u.username},
              {"role", u.role},
              {"fullName", u.fullName},
              {"active", u.active}};
}

json patientToJson(const patients::Patient& p) {
  return json{{"id", p.id},
              {"name", p.name},
              {"phone", p.phone},
              {"email", p.email},
              {"dateOfBirth", p.dateOfBirth},
              {"insuranceId", p.insuranceId},
              {"visitCount", p.visitCount},
              {"createdAt", p.createdAt}};
}

patients::Patient patientFromJson(const json& j) {
  patients::Patient p;
  p.name = j.value("name", "");
  p.phone = j.value("phone", "");
  p.email = j.value("email", "");
  p.dateOfBirth = j.value("dateOfBirth", "");
  p.insuranceId = j.value("insuranceId", "");
  p.visitCount = j.value("visitCount", 0);
  return p;
}

json doctorToJson(const doctors::Doctor& d) {
  return json{{"id", d.id},
              {"name", d.name},
              {"specialty", d.specialty},
              {"consultationFee", d.consultationFee},
              {"phone", d.phone},
              {"email", d.email}};
}

doctors::Doctor doctorFromJson(const json& j) {
  doctors::Doctor d;
  d.name = j.value("name", "");
  d.specialty = j.value("specialty", "");
  d.consultationFee = j.value("consultationFee", 0.0);
  d.phone = j.value("phone", "");
  d.email = j.value("email", "");
  return d;
}

json scheduleToJson(const doctors::DoctorSchedule& s) {
  return json{{"id", s.id},
              {"doctorId", s.doctorId},
              {"dayOfWeek", s.dayOfWeek},
              {"startTime", s.startTime},
              {"endTime", s.endTime},
              {"slotMinutes", s.slotMinutes}};
}

json appointmentToJson(const appointments::Appointment& a) {
  return json{{"id", a.id},         {"patientId", a.patientId}, {"doctorId", a.doctorId},
              {"date", a.date},     {"startTime", a.startTime}, {"endTime", a.endTime},
              {"status", a.status}, {"notes", a.notes}};
}

json invoiceToJson(const billing::Invoice& inv) {
  return json{{"id", inv.id},
              {"appointmentId", inv.appointmentId},
              {"patientId", inv.patientId},
              {"subtotal", inv.subtotal},
              {"discountAmount", inv.discountAmount},
              {"totalAmount", inv.totalAmount},
              {"discountType", inv.discountType},
              {"status", inv.status},
              {"createdAt", inv.createdAt}};
}

json paymentToJson(const billing::Payment& p) {
  return json{{"id", p.id},         {"invoiceId", p.invoiceId},           {"amount", p.amount},
              {"method", p.method}, {"transactionRef", p.transactionRef}, {"status", p.status},
              {"paidAt", p.paidAt}};
}

json notificationToJson(const notifications::NotificationLog& n) {
  return json{{"id", n.id},           {"channel", n.channel}, {"recipient", n.recipient},
              {"subject", n.subject}, {"message", n.message}, {"status", n.status},
              {"sentAt", n.sentAt}};
}

json revenueToJson(const reports::RevenueReport& r) {
  return json{{"totalBilled", r.totalBilled},
              {"totalCollected", r.totalCollected},
              {"totalDiscounts", r.totalDiscounts},
              {"paidInvoices", r.paidInvoices},
              {"unpaidInvoices", r.unpaidInvoices}};
}

json apptReportToJson(const reports::AppointmentReport& r) {
  return json{{"total", r.total},
              {"scheduled", r.scheduled},
              {"completed", r.completed},
              {"cancelled", r.cancelled}};
}

std::string readFileText(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in.is_open()) {
    return "";
  }
  std::ostringstream ss;
  ss << in.rdbuf();
  return ss.str();
}

const char* kSwaggerHtml = R"html(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <title>Clinic API - Swagger UI</title>
  <link rel="stylesheet" href="https://unpkg.com/swagger-ui-dist@5/swagger-ui.css" />
</head>
<body>
  <div id="swagger-ui"></div>
  <script src="https://unpkg.com/swagger-ui-dist@5/swagger-ui-bundle.js"></script>
  <script>
    window.onload = () => {
      SwaggerUIBundle({ url: '/api/openapi.yaml', dom_id: '#swagger-ui' });
    };
  </script>
</body>
</html>
)html";

std::optional<int> optionalIntParam(const httplib::Request& req, const char* name) {
  if (!req.has_param(name)) {
    return std::nullopt;
  }
  const std::string val = req.get_param_value(name);
  if (val.empty()) {
    return std::nullopt;
  }
  return std::stoi(val);
}

std::string stringParam(const httplib::Request& req, const char* name) {
  return req.has_param(name) ? req.get_param_value(name) : "";
}

}  // namespace

RestServer::RestServer(facade::ClinicFacade& facade, std::string web_dir, std::string openapi_path)
    : facade_(facade),
      web_dir_(std::move(web_dir)),
      openapi_path_(std::move(openapi_path)),
      server_(std::make_unique<httplib::Server>()) {}

RestServer::~RestServer() {
  stop();
}

int RestServer::bind(const std::string& host, int port) {
  registerRoutes();
  if (port == 0) {
    port_ = server_->bind_to_any_port(host);
  } else if (server_->bind_to_port(host, port)) {
    port_ = port;
  }
  return port_;
}

void RestServer::startBlocking(const std::string& host, int port) {
  if (bind(host, port) > 0) {
    core::Logger::instance().info("Clinic REST server listening on " + host + ":" +
                                  std::to_string(port_));
    server_->listen_after_bind();
  }
}

void RestServer::startAsync(const std::string& host, int port) {
  if (bind(host, port) > 0) {
    thread_ = std::thread([this]() { server_->listen_after_bind(); });
    server_->wait_until_ready();
  }
}

void RestServer::stop() {
  if (server_) {
    server_->stop();
  }
  if (thread_.joinable()) {
    thread_.join();
  }
}

void RestServer::registerRoutes() {
  auto require_auth = [this](const httplib::Request& req,
                             httplib::Response& res) -> std::optional<auth::User> {
    const std::string hdr = req.get_header_value("Authorization");
    const std::string prefix = "Bearer ";
    if (hdr.size() <= prefix.size() || hdr.compare(0, prefix.size(), prefix) != 0) {
      sendError(res, 401, "Missing or invalid Authorization header");
      return std::nullopt;
    }
    auto user = facade_.verifyToken(hdr.substr(prefix.size()));
    if (!user.has_value()) {
      sendError(res, 401, "Invalid or expired token");
      return std::nullopt;
    }
    return user;
  };

  // Health, OpenAPI & Swagger UI
  server_->Get("/api/health", [](const httplib::Request&, httplib::Response& res) {
    sendJson(res, 200, json{{"status", "ok"}, {"version", "1.0.0"}});
  });

  server_->Get("/docs", [](const httplib::Request&, httplib::Response& res) {
    res.status = 200;
    res.set_content(kSwaggerHtml, "text/html");
  });

  server_->Get("/api/openapi.yaml", [this](const httplib::Request&, httplib::Response& res) {
    std::string spec = readFileText(openapi_path_);
    if (spec.empty()) {
      spec = readFileText("../" + openapi_path_);
    }
    if (spec.empty()) {
      sendError(res, 404, "openapi.yaml not found");
      return;
    }
    res.status = 200;
    res.set_content(spec, "application/yaml");
  });

  // Auth
  server_->Post("/api/auth/register", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto j = json::parse(req.body);
      auto user =
          facade_.registerUser(j.at("username"), j.at("password"), j.at("role"), j.at("fullName"));
      sendJson(res, 201, userToJson(user));
    } catch (const std::exception& ex) {
      sendError(res, mapExceptionStatus(ex), ex.what());
    }
  });

  server_->Post("/api/auth/login", [this](const httplib::Request& req, httplib::Response& res) {
    try {
      const auto j = json::parse(req.body);
      auto session = facade_.login(j.at("username"), j.at("password"));
      sendJson(res, 200, json{{"token", session.token}, {"user", userToJson(session.user)}});
    } catch (const std::exception& ex) {
      sendError(res, mapExceptionStatus(ex), ex.what());
    }
  });

  server_->Get("/api/auth/me", [require_auth](const httplib::Request& req, httplib::Response& res) {
    auto user = require_auth(req, res);
    if (user.has_value()) {
      sendJson(res, 200, userToJson(*user));
    }
  });

  server_->Get("/api/users",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 auto user = require_auth(req, res);
                 if (!user.has_value()) {
                   return;
                 }
                 if (user->role != "admin") {
                   sendError(res, 403, "Admin role required");
                   return;
                 }
                 json arr = json::array();
                 for (const auto& u : facade_.listUsers()) {
                   arr.push_back(userToJson(u));
                 }
                 sendJson(res, 200, arr);
               });

  // Patients
  server_->Get("/api/patients",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 json arr = json::array();
                 for (const auto& p : facade_.listPatients(stringParam(req, "q"))) {
                   arr.push_back(patientToJson(p));
                 }
                 sendJson(res, 200, arr);
               });

  server_->Post("/api/patients",
                [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                  if (!require_auth(req, res)) {
                    return;
                  }
                  try {
                    auto created = facade_.createPatient(patientFromJson(json::parse(req.body)));
                    sendJson(res, 201, patientToJson(created));
                  } catch (const std::exception& ex) {
                    sendError(res, mapExceptionStatus(ex), ex.what());
                  }
                });

  server_->Get(R"(/api/patients/(\d+))",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 auto p = facade_.getPatient(std::stoi(req.matches[1]));
                 if (!p.has_value()) {
                   sendError(res, 404, "Patient not found");
                   return;
                 }
                 sendJson(res, 200, patientToJson(*p));
               });

  server_->Put(R"(/api/patients/(\d+))",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 try {
                   auto updated = facade_.updatePatient(std::stoi(req.matches[1]),
                                                        patientFromJson(json::parse(req.body)));
                   sendJson(res, 200, patientToJson(updated));
                 } catch (const std::exception& ex) {
                   sendError(res, mapExceptionStatus(ex), ex.what());
                 }
               });

  server_->Delete(R"(/api/patients/(\d+))",
                  [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                    if (!require_auth(req, res)) {
                      return;
                    }
                    if (!facade_.deletePatient(std::stoi(req.matches[1]))) {
                      sendError(res, 404, "Patient not found");
                      return;
                    }
                    res.status = 204;
                  });

  // Doctors & Schedules
  server_->Get("/api/doctors",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 json arr = json::array();
                 for (const auto& d : facade_.listDoctors(stringParam(req, "specialty"))) {
                   arr.push_back(doctorToJson(d));
                 }
                 sendJson(res, 200, arr);
               });

  server_->Post("/api/doctors",
                [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                  if (!require_auth(req, res)) {
                    return;
                  }
                  try {
                    auto created = facade_.createDoctor(doctorFromJson(json::parse(req.body)));
                    sendJson(res, 201, doctorToJson(created));
                  } catch (const std::exception& ex) {
                    sendError(res, mapExceptionStatus(ex), ex.what());
                  }
                });

  server_->Get(R"(/api/doctors/(\d+))",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 auto d = facade_.getDoctor(std::stoi(req.matches[1]));
                 if (!d.has_value()) {
                   sendError(res, 404, "Doctor not found");
                   return;
                 }
                 sendJson(res, 200, doctorToJson(*d));
               });

  server_->Put(R"(/api/doctors/(\d+))",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 try {
                   auto updated = facade_.updateDoctor(std::stoi(req.matches[1]),
                                                       doctorFromJson(json::parse(req.body)));
                   sendJson(res, 200, doctorToJson(updated));
                 } catch (const std::exception& ex) {
                   sendError(res, mapExceptionStatus(ex), ex.what());
                 }
               });

  server_->Delete(R"(/api/doctors/(\d+))",
                  [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                    if (!require_auth(req, res)) {
                      return;
                    }
                    if (!facade_.deleteDoctor(std::stoi(req.matches[1]))) {
                      sendError(res, 404, "Doctor not found");
                      return;
                    }
                    res.status = 204;
                  });

  server_->Get(R"(/api/doctors/(\d+)/schedules)",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 json arr = json::array();
                 for (const auto& s : facade_.getDoctorSchedules(std::stoi(req.matches[1]))) {
                   arr.push_back(scheduleToJson(s));
                 }
                 sendJson(res, 200, arr);
               });

  server_->Post(R"(/api/doctors/(\d+)/schedules)",
                [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                  if (!require_auth(req, res)) {
                    return;
                  }
                  try {
                    const auto j = json::parse(req.body);
                    doctors::DoctorSchedule sched;
                    sched.dayOfWeek = j.at("dayOfWeek");
                    sched.startTime = j.at("startTime");
                    sched.endTime = j.at("endTime");
                    sched.slotMinutes = j.value("slotMinutes", 30);
                    auto created = facade_.addDoctorSchedule(std::stoi(req.matches[1]), sched);
                    sendJson(res, 201, scheduleToJson(created));
                  } catch (const std::exception& ex) {
                    sendError(res, mapExceptionStatus(ex), ex.what());
                  }
                });

  server_->Delete(
      R"(/api/doctors/(\d+)/schedules/(\d+))",
      [this, require_auth](const httplib::Request& req, httplib::Response& res) {
        if (!require_auth(req, res)) {
          return;
        }
        if (!facade_.removeDoctorSchedule(std::stoi(req.matches[1]), std::stoi(req.matches[2]))) {
          sendError(res, 404, "Schedule not found");
          return;
        }
        res.status = 204;
      });

  // Appointments
  server_->Get("/api/appointments",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 json arr = json::array();
                 for (const auto& a : facade_.listAppointments(
                          optionalIntParam(req, "patientId"), optionalIntParam(req, "doctorId"),
                          stringParam(req, "date"), stringParam(req, "status"))) {
                   arr.push_back(appointmentToJson(a));
                 }
                 sendJson(res, 200, arr);
               });

  server_->Post("/api/appointments",
                [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                  if (!require_auth(req, res)) {
                    return;
                  }
                  try {
                    const auto j = json::parse(req.body);
                    appointments::Appointment input;
                    input.patientId = j.at("patientId");
                    input.doctorId = j.at("doctorId");
                    input.date = j.at("date");
                    input.startTime = j.at("startTime");
                    input.endTime = j.at("endTime");
                    input.notes = j.value("notes", "");
                    auto created = facade_.bookAppointment(input);
                    sendJson(res, 201, appointmentToJson(created));
                  } catch (const std::exception& ex) {
                    sendError(res, mapExceptionStatus(ex), ex.what());
                  }
                });

  server_->Get(R"(/api/appointments/(\d+))",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 auto a = facade_.getAppointment(std::stoi(req.matches[1]));
                 if (!a.has_value()) {
                   sendError(res, 404, "Appointment not found");
                   return;
                 }
                 sendJson(res, 200, appointmentToJson(*a));
               });

  server_->Patch(R"(/api/appointments/(\d+)/reschedule)",
                 [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                   if (!require_auth(req, res)) {
                     return;
                   }
                   try {
                     const auto j = json::parse(req.body);
                     auto updated =
                         facade_.rescheduleAppointment(std::stoi(req.matches[1]), j.at("date"),
                                                       j.at("startTime"), j.at("endTime"));
                     sendJson(res, 200, appointmentToJson(updated));
                   } catch (const std::exception& ex) {
                     sendError(res, mapExceptionStatus(ex), ex.what());
                   }
                 });

  server_->Patch(R"(/api/appointments/(\d+)/cancel)",
                 [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                   if (!require_auth(req, res)) {
                     return;
                   }
                   try {
                     std::string reason;
                     if (!req.body.empty()) {
                       reason = json::parse(req.body).value("reason", "");
                     }
                     auto updated = facade_.cancelAppointment(std::stoi(req.matches[1]), reason);
                     sendJson(res, 200, appointmentToJson(updated));
                   } catch (const std::exception& ex) {
                     sendError(res, mapExceptionStatus(ex), ex.what());
                   }
                 });

  server_->Patch(R"(/api/appointments/(\d+)/complete)",
                 [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                   if (!require_auth(req, res)) {
                     return;
                   }
                   try {
                     auto updated = facade_.completeAppointment(std::stoi(req.matches[1]));
                     sendJson(res, 200, appointmentToJson(updated));
                   } catch (const std::exception& ex) {
                     sendError(res, mapExceptionStatus(ex), ex.what());
                   }
                 });

  // Billing & Payments
  server_->Get(
      "/api/invoices", [this, require_auth](const httplib::Request& req, httplib::Response& res) {
        if (!require_auth(req, res)) {
          return;
        }
        json arr = json::array();
        for (const auto& inv :
             facade_.listInvoices(optionalIntParam(req, "patientId"), stringParam(req, "status"))) {
          arr.push_back(invoiceToJson(inv));
        }
        sendJson(res, 200, arr);
      });

  server_->Post(
      "/api/invoices", [this, require_auth](const httplib::Request& req, httplib::Response& res) {
        if (!require_auth(req, res)) {
          return;
        }
        try {
          const auto j = json::parse(req.body);
          auto inv = facade_.generateInvoice(j.at("appointmentId"), j.value("discountType", "none"),
                                             j.value("extraCharges", 0.0));
          sendJson(res, 201, invoiceToJson(inv));
        } catch (const std::exception& ex) {
          sendError(res, mapExceptionStatus(ex), ex.what());
        }
      });

  server_->Get(R"(/api/invoices/(\d+))",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 auto inv = facade_.getInvoice(std::stoi(req.matches[1]));
                 if (!inv.has_value()) {
                   sendError(res, 404, "Invoice not found");
                   return;
                 }
                 sendJson(res, 200, invoiceToJson(*inv));
               });

  server_->Post(R"(/api/invoices/(\d+)/pay)",
                [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                  if (!require_auth(req, res)) {
                    return;
                  }
                  try {
                    const auto j = json::parse(req.body);
                    auto pay = facade_.payInvoice(std::stoi(req.matches[1]), j.at("method"),
                                                  j.value("cardToken", "tok_demo"));
                    if (pay.status == "failed") {
                      sendJson(res, 402, paymentToJson(pay));
                      return;
                    }
                    sendJson(res, 200, paymentToJson(pay));
                  } catch (const std::exception& ex) {
                    sendError(res, mapExceptionStatus(ex), ex.what());
                  }
                });

  server_->Get(R"(/api/invoices/(\d+)/payments)",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 json arr = json::array();
                 for (const auto& p : facade_.listPayments(std::stoi(req.matches[1]))) {
                   arr.push_back(paymentToJson(p));
                 }
                 sendJson(res, 200, arr);
               });

  // Notifications
  server_->Get("/api/notifications",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 json arr = json::array();
                 for (const auto& n : facade_.listNotifications(stringParam(req, "recipient"))) {
                   arr.push_back(notificationToJson(n));
                 }
                 sendJson(res, 200, arr);
               });

  server_->Post("/api/notifications/send",
                [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                  if (!require_auth(req, res)) {
                    return;
                  }
                  try {
                    const auto j = json::parse(req.body);
                    auto log = facade_.sendNotification(j.at("channel"), j.at("recipient"),
                                                        j.at("subject"), j.at("message"));
                    sendJson(res, 201, notificationToJson(log));
                  } catch (const std::exception& ex) {
                    sendError(res, mapExceptionStatus(ex), ex.what());
                  }
                });

  // Reports
  server_->Get("/api/reports/revenue", [this, require_auth](const httplib::Request& req,
                                                            httplib::Response& res) {
    if (!require_auth(req, res)) {
      return;
    }
    auto r = facade_.getRevenueReport(stringParam(req, "from"), stringParam(req, "to"));
    sendJson(res, 200, revenueToJson(r));
  });

  server_->Get("/api/reports/appointments", [this, require_auth](const httplib::Request& req,
                                                                 httplib::Response& res) {
    if (!require_auth(req, res)) {
      return;
    }
    auto r = facade_.getAppointmentReport(stringParam(req, "from"), stringParam(req, "to"));
    sendJson(res, 200, apptReportToJson(r));
  });

  server_->Get("/api/reports/summary",
               [this, require_auth](const httplib::Request& req, httplib::Response& res) {
                 if (!require_auth(req, res)) {
                   return;
                 }
                 auto s = facade_.getSummaryReport();
                 sendJson(res, 200,
                          json{{"patientCount", s.patientCount},
                               {"doctorCount", s.doctorCount},
                               {"appointments", apptReportToJson(s.appointments)},
                               {"revenue", revenueToJson(s.revenue)}});
               });

  // Static UI mount
  server_->set_mount_point("/", web_dir_);
}

}  // namespace clinic::api
