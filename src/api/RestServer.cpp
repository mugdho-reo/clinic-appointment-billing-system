#include "clinic/api/RestServer.hpp"

#include <httplib.h>

namespace clinic::api {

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

void RestServer::registerRoutes() {}

}  // namespace clinic::api
