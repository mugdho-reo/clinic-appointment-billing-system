#include "clinic/doctors/SqliteDoctorRepository.hpp"

#include <sqlite3.h>

#include <string>

namespace clinic::doctors {

namespace {
std::string colText(sqlite3_stmt* stmt, int col) {
  const unsigned char* text = sqlite3_column_text(stmt, col);
  return text ? reinterpret_cast<const char*>(text) : "";
}

Doctor mapDoctor(sqlite3_stmt* stmt) {
  Doctor d;
  d.id = sqlite3_column_int(stmt, 0);
  d.name = colText(stmt, 1);
  d.specialty = colText(stmt, 2);
  d.consultationFee = sqlite3_column_double(stmt, 3);
  d.phone = colText(stmt, 4);
  d.email = colText(stmt, 5);
  return d;
}

DoctorSchedule mapSchedule(sqlite3_stmt* stmt) {
  DoctorSchedule s;
  s.id = sqlite3_column_int(stmt, 0);
  s.doctorId = sqlite3_column_int(stmt, 1);
  s.dayOfWeek = sqlite3_column_int(stmt, 2);
  s.startTime = colText(stmt, 3);
  s.endTime = colText(stmt, 4);
  s.slotMinutes = sqlite3_column_int(stmt, 5);
  return s;
}
}  // namespace

SqliteDoctorRepository::SqliteDoctorRepository(core::Database& db) : db_(db) {
  db_.execute(R"sql(
    CREATE TABLE IF NOT EXISTS doctors (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      name TEXT NOT NULL,
      specialty TEXT NOT NULL,
      consultation_fee REAL NOT NULL,
      phone TEXT NOT NULL,
      email TEXT NOT NULL
    );
    CREATE TABLE IF NOT EXISTS doctor_schedules (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      doctor_id INTEGER NOT NULL,
      day_of_week INTEGER NOT NULL,
      start_time TEXT NOT NULL,
      end_time TEXT NOT NULL,
      slot_minutes INTEGER NOT NULL DEFAULT 30,
      FOREIGN KEY (doctor_id) REFERENCES doctors(id) ON DELETE CASCADE
    );
  )sql");
}

Doctor SqliteDoctorRepository::create(const Doctor& entity) {
  db_.executeParams(
      "INSERT INTO doctors (name, specialty, consultation_fee, phone, email) "
      "VALUES (?, ?, ?, ?, ?);",
      {entity.name, entity.specialty, std::to_string(entity.consultationFee), entity.phone,
       entity.email});
  Doctor created = entity;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::optional<Doctor> SqliteDoctorRepository::findById(int id) const {
  std::optional<Doctor> result;
  db_.query("SELECT id, name, specialty, consultation_fee, phone, email FROM doctors WHERE id = ?;",
            {std::to_string(id)}, [&](sqlite3_stmt* stmt) { result = mapDoctor(stmt); });
  return result;
}

std::vector<Doctor> SqliteDoctorRepository::findAll() const {
  std::vector<Doctor> list;
  db_.query("SELECT id, name, specialty, consultation_fee, phone, email FROM doctors ORDER BY id;",
            {}, [&](sqlite3_stmt* stmt) { list.push_back(mapDoctor(stmt)); });
  return list;
}

bool SqliteDoctorRepository::update(const Doctor& entity) {
  db_.executeParams(
      "UPDATE doctors SET name = ?, specialty = ?, consultation_fee = ?, phone = ?, email = ? "
      "WHERE id = ?;",
      {entity.name, entity.specialty, std::to_string(entity.consultationFee), entity.phone,
       entity.email, std::to_string(entity.id)});
  return db_.changes() > 0;
}

bool SqliteDoctorRepository::remove(int id) {
  db_.executeParams("DELETE FROM doctors WHERE id = ?;", {std::to_string(id)});
  return db_.changes() > 0;
}

std::vector<Doctor> SqliteDoctorRepository::findBySpecialty(const std::string& specialty) const {
  std::vector<Doctor> list;
  db_.query(
      "SELECT id, name, specialty, consultation_fee, phone, email FROM doctors "
      "WHERE LOWER(specialty) = LOWER(?) ORDER BY id;",
      {specialty}, [&](sqlite3_stmt* stmt) { list.push_back(mapDoctor(stmt)); });
  return list;
}

DoctorSchedule SqliteDoctorRepository::addSchedule(const DoctorSchedule& schedule) {
  db_.executeParams(
      "INSERT INTO doctor_schedules (doctor_id, day_of_week, start_time, end_time, slot_minutes) "
      "VALUES (?, ?, ?, ?, ?);",
      {std::to_string(schedule.doctorId), std::to_string(schedule.dayOfWeek), schedule.startTime,
       schedule.endTime, std::to_string(schedule.slotMinutes)});
  DoctorSchedule created = schedule;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::vector<DoctorSchedule> SqliteDoctorRepository::getSchedules(int doctor_id) const {
  std::vector<DoctorSchedule> list;
  db_.query(
      "SELECT id, doctor_id, day_of_week, start_time, end_time, slot_minutes "
      "FROM doctor_schedules WHERE doctor_id = ? ORDER BY day_of_week, start_time;",
      {std::to_string(doctor_id)}, [&](sqlite3_stmt* stmt) { list.push_back(mapSchedule(stmt)); });
  return list;
}

bool SqliteDoctorRepository::removeSchedule(int doctor_id, int schedule_id) {
  db_.executeParams("DELETE FROM doctor_schedules WHERE doctor_id = ? AND id = ?;",
                    {std::to_string(doctor_id), std::to_string(schedule_id)});
  return db_.changes() > 0;
}

}  // namespace clinic::doctors
