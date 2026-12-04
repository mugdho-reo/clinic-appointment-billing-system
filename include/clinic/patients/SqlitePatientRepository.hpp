#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/Database.hpp"
#include "clinic/patients/Patient.hpp"

namespace clinic::patients {

class SqlitePatientRepository : public IPatientRepository {
 public:
  explicit SqlitePatientRepository(core::Database& db);

  Patient create(const Patient& entity) override;
  std::optional<Patient> findById(int id) const override;
  std::vector<Patient> findAll() const override;
  bool update(const Patient& entity) override;
  bool remove(int id) override;
  std::vector<Patient> searchByNameOrPhone(const std::string& query) const override;

 private:
  core::Database& db_;
};

}  // namespace clinic::patients
