#include "clinic/patients/SqlitePatientRepository.hpp"

#include <sqlite3.h>

#include <string>

namespace clinic::patients {

namespace {
std::string colText(sqlite3_stmt* stmt, int col) {
  const unsigned char* text = sqlite3_column_text(stmt, col);
  return text ? reinterpret_cast<const char*>(text) : "";
}

Patient mapRow(sqlite3_stmt* stmt) {
  Patient p;
  p.id = sqlite3_column_int(stmt, 0);
  p.name = colText(stmt, 1);
  p.phone = colText(stmt, 2);
  p.email = colText(stmt, 3);
  p.dateOfBirth = colText(stmt, 4);
  p.insuranceId = colText(stmt, 5);
  p.visitCount = sqlite3_column_int(stmt, 6);
  p.createdAt = colText(stmt, 7);
  return p;
}
}  // namespace

SqlitePatientRepository::SqlitePatientRepository(core::Database& db) : db_(db) {
  db_.execute(R"sql(
    CREATE TABLE IF NOT EXISTS patients (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      name TEXT NOT NULL,
      phone TEXT NOT NULL,
      email TEXT NOT NULL,
      date_of_birth TEXT NOT NULL,
      insurance_id TEXT NOT NULL DEFAULT '',
      visit_count INTEGER NOT NULL DEFAULT 0,
      created_at TEXT NOT NULL
    );
  )sql");
}

Patient SqlitePatientRepository::create(const Patient& entity) {
  db_.executeParams(
      "INSERT INTO patients (name, phone, email, date_of_birth, insurance_id, visit_count, "
      "created_at) VALUES (?, ?, ?, ?, ?, ?, ?);",
      {entity.name, entity.phone, entity.email, entity.dateOfBirth, entity.insuranceId,
       std::to_string(entity.visitCount), entity.createdAt});
  Patient created = entity;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::optional<Patient> SqlitePatientRepository::findById(int id) const {
  std::optional<Patient> result;
  db_.query(
      "SELECT id, name, phone, email, date_of_birth, insurance_id, visit_count, created_at "
      "FROM patients WHERE id = ?;",
      {std::to_string(id)}, [&](sqlite3_stmt* stmt) { result = mapRow(stmt); });
  return result;
}

std::vector<Patient> SqlitePatientRepository::findAll() const {
  std::vector<Patient> list;
  db_.query(
      "SELECT id, name, phone, email, date_of_birth, insurance_id, visit_count, created_at "
      "FROM patients ORDER BY id;",
      {}, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

bool SqlitePatientRepository::update(const Patient& entity) {
  db_.executeParams(
      "UPDATE patients SET name = ?, phone = ?, email = ?, date_of_birth = ?, "
      "insurance_id = ?, visit_count = ? WHERE id = ?;",
      {entity.name, entity.phone, entity.email, entity.dateOfBirth, entity.insuranceId,
       std::to_string(entity.visitCount), std::to_string(entity.id)});
  return db_.changes() > 0;
}

bool SqlitePatientRepository::remove(int id) {
  db_.executeParams("DELETE FROM patients WHERE id = ?;", {std::to_string(id)});
  return db_.changes() > 0;
}

std::vector<Patient> SqlitePatientRepository::searchByNameOrPhone(const std::string& query) const {
  std::vector<Patient> list;
  const std::string pattern = "%" + query + "%";
  db_.query(
      "SELECT id, name, phone, email, date_of_birth, insurance_id, visit_count, created_at "
      "FROM patients WHERE name LIKE ? OR phone LIKE ? ORDER BY id;",
      {pattern, pattern}, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

}  // namespace clinic::patients
