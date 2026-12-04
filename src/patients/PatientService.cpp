#include "clinic/patients/PatientService.hpp"

#include <cctype>
#include <stdexcept>

namespace clinic::patients {

namespace {
bool isIsoDate(const std::string& s) {
  if (s.size() != 10 || s[4] != '-' || s[7] != '-') {
    return false;
  }
  for (size_t i = 0; i < s.size(); ++i) {
    if (i == 4 || i == 7) {
      continue;
    }
    if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
      return false;
    }
  }
  return true;
}
}  // namespace

PatientService::PatientService(IPatientRepository& repo, const core::IClock& clock)
    : repo_(repo), clock_(clock) {}

void PatientService::validatePatient(const Patient& input) {
  if (input.name.empty()) {
    throw std::invalid_argument("Patient name is required");
  }
  if (input.phone.empty()) {
    throw std::invalid_argument("Patient phone is required");
  }
  if (input.email.find('@') == std::string::npos || input.email.find('.') == std::string::npos) {
    throw std::invalid_argument("Patient email is invalid");
  }
  if (!isIsoDate(input.dateOfBirth)) {
    throw std::invalid_argument("Patient dateOfBirth must be YYYY-MM-DD");
  }
}

Patient PatientService::createPatient(const Patient& input) {
  validatePatient(input);
  Patient to_create = input;
  if (to_create.createdAt.empty()) {
    to_create.createdAt = clock_.nowIso();
  }
  return repo_.create(to_create);
}

std::optional<Patient> PatientService::getPatient(int id) const {
  return repo_.findById(id);
}

std::vector<Patient> PatientService::listPatients(const std::string& query) const {
  if (query.empty()) {
    return repo_.findAll();
  }
  return repo_.searchByNameOrPhone(query);
}

Patient PatientService::updatePatient(int id, const Patient& input) {
  validatePatient(input);
  auto existing = repo_.findById(id);
  if (!existing.has_value()) {
    throw std::runtime_error("Patient not found");
  }
  Patient updated = input;
  updated.id = id;
  updated.createdAt = existing->createdAt;
  if (!repo_.update(updated)) {
    throw std::runtime_error("Failed to update patient");
  }
  return updated;
}

bool PatientService::deletePatient(int id) {
  return repo_.remove(id);
}

Patient PatientService::recordVisit(int id) {
  auto existing = repo_.findById(id);
  if (!existing.has_value()) {
    throw std::runtime_error("Patient not found");
  }
  existing->visitCount += 1;
  if (!repo_.update(*existing)) {
    throw std::runtime_error("Failed to record patient visit");
  }
  return *existing;
}

}  // namespace clinic::patients
