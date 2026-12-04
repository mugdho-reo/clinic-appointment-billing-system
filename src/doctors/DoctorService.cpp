#include "clinic/doctors/DoctorService.hpp"

namespace clinic::doctors {

DoctorService::DoctorService(IDoctorRepository& repo) : repo_(repo) {}
Doctor DoctorService::createDoctor(const Doctor&) {
  return {};
}
std::optional<Doctor> DoctorService::getDoctor(int) const {
  return std::nullopt;
}
std::vector<Doctor> DoctorService::listDoctors(const std::string&) const {
  return {};
}
Doctor DoctorService::updateDoctor(int, const Doctor&) {
  return {};
}
bool DoctorService::deleteDoctor(int) {
  return false;
}
DoctorSchedule DoctorService::addSchedule(int, const DoctorSchedule&) {
  return {};
}
std::vector<DoctorSchedule> DoctorService::getSchedules(int) const {
  return {};
}
bool DoctorService::removeSchedule(int, int) {
  return false;
}
int DoctorService::parseTimeMinutes(const std::string&) {
  return -1;
}
void DoctorService::validateDoctor(const Doctor&) {}

}  // namespace clinic::doctors
