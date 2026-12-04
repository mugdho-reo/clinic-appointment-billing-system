#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/IClock.hpp"
#include "clinic/patients/Patient.hpp"

namespace clinic::patients {

class PatientService {
 public:
  PatientService(IPatientRepository& repo, const core::IClock& clock);

  Patient createPatient(const Patient& input);
  std::optional<Patient> getPatient(int id) const;
  std::vector<Patient> listPatients(const std::string& query = "") const;
  Patient updatePatient(int id, const Patient& input);
  bool deletePatient(int id);
  Patient recordVisit(int id);

 private:
  static void validatePatient(const Patient& input);

  IPatientRepository& repo_;
  const core::IClock& clock_;
};

}  // namespace clinic::patients
