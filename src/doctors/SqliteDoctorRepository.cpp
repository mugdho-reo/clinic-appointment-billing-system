#include "clinic/doctors/SqliteDoctorRepository.hpp"

namespace clinic::doctors {

SqliteDoctorRepository::SqliteDoctorRepository(core::Database& db) : db_(db) {}
Doctor SqliteDoctorRepository::create(const Doctor&) {
  return {};
}
std::optional<Doctor> SqliteDoctorRepository::findById(int) const {
  return std::nullopt;
}
std::vector<Doctor> SqliteDoctorRepository::findAll() const {
  return {};
}
bool SqliteDoctorRepository::update(const Doctor&) {
  return false;
}
bool SqliteDoctorRepository::remove(int) {
  return false;
}
std::vector<Doctor> SqliteDoctorRepository::findBySpecialty(const std::string&) const {
  return {};
}
DoctorSchedule SqliteDoctorRepository::addSchedule(const DoctorSchedule&) {
  return {};
}
std::vector<DoctorSchedule> SqliteDoctorRepository::getSchedules(int) const {
  return {};
}
bool SqliteDoctorRepository::removeSchedule(int, int) {
  return false;
}

}  // namespace clinic::doctors
