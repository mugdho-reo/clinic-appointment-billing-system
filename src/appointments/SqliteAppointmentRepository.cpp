#include "clinic/appointments/SqliteAppointmentRepository.hpp"

namespace clinic::appointments {

SqliteAppointmentRepository::SqliteAppointmentRepository(core::Database& db) : db_(db) {}
Appointment SqliteAppointmentRepository::create(const Appointment&) {
  return {};
}
std::optional<Appointment> SqliteAppointmentRepository::findById(int) const {
  return std::nullopt;
}
std::vector<Appointment> SqliteAppointmentRepository::findAll() const {
  return {};
}
bool SqliteAppointmentRepository::update(const Appointment&) {
  return false;
}
bool SqliteAppointmentRepository::remove(int) {
  return false;
}
std::vector<Appointment> SqliteAppointmentRepository::findByDoctorAndDate(
    int, const std::string&) const {
  return {};
}
std::vector<Appointment> SqliteAppointmentRepository::findFiltered(std::optional<int>,
                                                                   std::optional<int>,
                                                                   const std::string&,
                                                                   const std::string&) const {
  return {};
}

}  // namespace clinic::appointments
