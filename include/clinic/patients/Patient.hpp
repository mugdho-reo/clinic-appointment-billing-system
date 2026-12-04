#pragma once

#include <optional>
#include <string>
#include <vector>

#include "clinic/core/IRepository.hpp"

namespace clinic::patients {

struct Patient {
  int id = 0;
  std::string name;
  std::string phone;
  std::string email;
  std::string dateOfBirth;
  std::string insuranceId;
  int visitCount = 0;
  std::string createdAt;
};

class IPatientRepository : public core::IRepository<Patient> {
 public:
  ~IPatientRepository() override = default;
  virtual std::vector<Patient> searchByNameOrPhone(const std::string& query) const = 0;
};

}  // namespace clinic::patients
