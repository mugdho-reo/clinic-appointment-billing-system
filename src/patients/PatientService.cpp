#include "clinic/patients/PatientService.hpp"

namespace clinic::patients {

PatientService::PatientService(IPatientRepository& repo, const core::IClock& clock)
    : repo_(repo), clock_(clock) {}

Patient PatientService::createPatient(const Patient&) {
  return {};
}
std::optional<Patient> PatientService::getPatient(int) const {
  return std::nullopt;
}
std::vector<Patient> PatientService::listPatients(const std::string&) const {
  return {};
}
Patient PatientService::updatePatient(int, const Patient&) {
  return {};
}
bool PatientService::deletePatient(int) {
  return false;
}
Patient PatientService::recordVisit(int) {
  return {};
}
void PatientService::validatePatient(const Patient&) {}

}  // namespace clinic::patients
