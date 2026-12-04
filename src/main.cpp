#include <cstdlib>
#include <iostream>
#include <string>

#include "clinic/api/RestServer.hpp"
#include "clinic/facade/ClinicFacade.hpp"

namespace {
std::string envOr(const char* name, const std::string& fallback) {
  const char* val = std::getenv(name);
  return (val && val[0] != '\0') ? std::string(val) : fallback;
}
}  // namespace

int main(int argc, char* argv[]) {
  std::string host = envOr("CLINIC_HOST", "0.0.0.0");
  int port = std::stoi(envOr("CLINIC_PORT", "8080"));
  std::string db_path = envOr("CLINIC_DB", "clinic.db");
  std::string web_dir = envOr("CLINIC_WEB_DIR", "web");
  std::string openapi_path = envOr("CLINIC_OPENAPI", "api/openapi.yaml");

  for (int i = 1; i + 1 < argc; i += 2) {
    const std::string flag = argv[i];
    const std::string val = argv[i + 1];
    if (flag == "--host") {
      host = val;
    } else if (flag == "--port") {
      port = std::stoi(val);
    } else if (flag == "--db") {
      db_path = val;
    } else if (flag == "--web-dir") {
      web_dir = val;
    } else if (flag == "--openapi") {
      openapi_path = val;
    }
  }

  clinic::facade::ClinicFacade facade(db_path);
  if (facade.listUsers().empty()) {
    facade.registerUser("admin", "admin123", "admin", "Clinic Administrator");
  }

  clinic::api::RestServer server(facade, web_dir, openapi_path);
  std::cout << "Starting Clinic Appointment & Billing System on http://" << host << ":" << port
            << " (Swagger UI at /docs)\n";
  server.startBlocking(host, port);
  return 0;
}
