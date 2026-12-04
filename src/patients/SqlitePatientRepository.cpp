#include "clinic/patients/SqlitePatientRepository.hpp"

namespace clinic::patients {

SqlitePatientRepository::SqlitePatientRepository(core::Database& db) : db_(db) {}
Patient SqlitePatientRepository::create(const Patient&) {
  return {};
}
std::optional<Patient> SqlitePatientRepository::findById(int) const {
  return std::nullopt;
}
std::vector<Patient> SqlitePatientRepository::findAll() const {
  return {};
}
bool SqlitePatientRepository::update(const Patient&) {
  return false;
}
bool SqlitePatientRepository::remove(int) {
  return false;
}
std::vector<Patient> SqlitePatientRepository::searchByNameOrPhone(const std::string&) const {
  return {};
}

}  // namespace clinic::patients
