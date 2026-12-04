#include "clinic/appointments/SqliteAppointmentRepository.hpp"

#include <sqlite3.h>

#include <string>

namespace clinic::appointments {

namespace {
std::string colText(sqlite3_stmt* stmt, int col) {
  const unsigned char* text = sqlite3_column_text(stmt, col);
  return text ? reinterpret_cast<const char*>(text) : "";
}

Appointment mapRow(sqlite3_stmt* stmt) {
  Appointment a;
  a.id = sqlite3_column_int(stmt, 0);
  a.patientId = sqlite3_column_int(stmt, 1);
  a.doctorId = sqlite3_column_int(stmt, 2);
  a.date = colText(stmt, 3);
  a.startTime = colText(stmt, 4);
  a.endTime = colText(stmt, 5);
  a.status = colText(stmt, 6);
  a.notes = colText(stmt, 7);
  return a;
}
}  // namespace

SqliteAppointmentRepository::SqliteAppointmentRepository(core::Database& db) : db_(db) {
  db_.execute(R"sql(
    CREATE TABLE IF NOT EXISTS appointments (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      patient_id INTEGER NOT NULL,
      doctor_id INTEGER NOT NULL,
      date TEXT NOT NULL,
      start_time TEXT NOT NULL,
      end_time TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'scheduled',
      notes TEXT NOT NULL DEFAULT '',
      FOREIGN KEY (patient_id) REFERENCES patients(id) ON DELETE CASCADE,
      FOREIGN KEY (doctor_id) REFERENCES doctors(id) ON DELETE CASCADE
    );
  )sql");
}

Appointment SqliteAppointmentRepository::create(const Appointment& entity) {
  db_.executeParams(
      "INSERT INTO appointments (patient_id, doctor_id, date, start_time, end_time, status, "
      "notes) VALUES (?, ?, ?, ?, ?, ?, ?);",
      {std::to_string(entity.patientId), std::to_string(entity.doctorId), entity.date,
       entity.startTime, entity.endTime, entity.status, entity.notes});
  Appointment created = entity;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::optional<Appointment> SqliteAppointmentRepository::findById(int id) const {
  std::optional<Appointment> result;
  db_.query(
      "SELECT id, patient_id, doctor_id, date, start_time, end_time, status, notes "
      "FROM appointments WHERE id = ?;",
      {std::to_string(id)}, [&](sqlite3_stmt* stmt) { result = mapRow(stmt); });
  return result;
}

std::vector<Appointment> SqliteAppointmentRepository::findAll() const {
  std::vector<Appointment> list;
  db_.query(
      "SELECT id, patient_id, doctor_id, date, start_time, end_time, status, notes "
      "FROM appointments ORDER BY date, start_time, id;",
      {}, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

bool SqliteAppointmentRepository::update(const Appointment& entity) {
  db_.executeParams(
      "UPDATE appointments SET patient_id = ?, doctor_id = ?, date = ?, start_time = ?, "
      "end_time = ?, status = ?, notes = ? WHERE id = ?;",
      {std::to_string(entity.patientId), std::to_string(entity.doctorId), entity.date,
       entity.startTime, entity.endTime, entity.status, entity.notes, std::to_string(entity.id)});
  return db_.changes() > 0;
}

bool SqliteAppointmentRepository::remove(int id) {
  db_.executeParams("DELETE FROM appointments WHERE id = ?;", {std::to_string(id)});
  return db_.changes() > 0;
}

std::vector<Appointment> SqliteAppointmentRepository::findByDoctorAndDate(
    int doctor_id, const std::string& date) const {
  std::vector<Appointment> list;
  db_.query(
      "SELECT id, patient_id, doctor_id, date, start_time, end_time, status, notes "
      "FROM appointments WHERE doctor_id = ? AND date = ? ORDER BY start_time;",
      {std::to_string(doctor_id), date}, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

std::vector<Appointment> SqliteAppointmentRepository::findFiltered(
    std::optional<int> patient_id, std::optional<int> doctor_id, const std::string& date,
    const std::string& status) const {
  std::string sql =
      "SELECT id, patient_id, doctor_id, date, start_time, end_time, status, notes "
      "FROM appointments WHERE 1=1";
  std::vector<std::string> params;
  if (patient_id.has_value()) {
    sql += " AND patient_id = ?";
    params.push_back(std::to_string(*patient_id));
  }
  if (doctor_id.has_value()) {
    sql += " AND doctor_id = ?";
    params.push_back(std::to_string(*doctor_id));
  }
  if (!date.empty()) {
    sql += " AND date = ?";
    params.push_back(date);
  }
  if (!status.empty()) {
    sql += " AND status = ?";
    params.push_back(status);
  }
  sql += " ORDER BY date, start_time, id;";

  std::vector<Appointment> list;
  db_.query(sql, params, [&](sqlite3_stmt* stmt) { list.push_back(mapRow(stmt)); });
  return list;
}

}  // namespace clinic::appointments
