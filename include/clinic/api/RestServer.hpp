#pragma once

#include <memory>
#include <string>
#include <thread>

#include "clinic/facade/ClinicFacade.hpp"

namespace httplib {
class Server;
}

namespace clinic::api {

/**
 * @brief REST API server built on cpp-httplib delegating to ClinicFacade.
 */
class RestServer {
 public:
  RestServer(facade::ClinicFacade& facade, std::string web_dir = "web",
             std::string openapi_path = "api/openapi.yaml");
  ~RestServer();

  RestServer(const RestServer&) = delete;
  RestServer& operator=(const RestServer&) = delete;

  int bind(const std::string& host = "127.0.0.1", int port = 0);
  void startBlocking(const std::string& host = "0.0.0.0", int port = 8080);
  void startAsync(const std::string& host = "127.0.0.1", int port = 0);
  void stop();
  int port() const { return port_; }

 private:
  void registerRoutes();

  facade::ClinicFacade& facade_;
  std::string web_dir_;
  std::string openapi_path_;
  std::unique_ptr<httplib::Server> server_;
  std::thread thread_;
  int port_ = 0;
};

}  // namespace clinic::api
