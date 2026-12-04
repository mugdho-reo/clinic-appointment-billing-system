#include "clinic/core/Database.hpp"

namespace clinic::core {

Database::Database(const std::string&) {}
Database::~Database() = default;
void Database::execute(const std::string&) {}
void Database::executeParams(const std::string&, const std::vector<std::string>&) {}
void Database::query(const std::string&, const std::vector<std::string>&,
                     const std::function<void(sqlite3_stmt*)>&) const {}
int64_t Database::lastInsertRowId() const {
  return 0;
}
int Database::changes() const {
  return 0;
}

}  // namespace clinic::core
