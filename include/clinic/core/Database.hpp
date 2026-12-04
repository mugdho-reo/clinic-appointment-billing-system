#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

struct sqlite3;
struct sqlite3_stmt;

namespace clinic::core {

/**
 * @brief RAII wrapper around SQLite3 database connection and prepared statements.
 */
class Database {
 public:
  explicit Database(const std::string& path = ":memory:");
  ~Database();

  Database(const Database&) = delete;
  Database& operator=(const Database&) = delete;

  void execute(const std::string& sql);
  void executeParams(const std::string& sql, const std::vector<std::string>& params);
  void query(const std::string& sql, const std::vector<std::string>& params,
             const std::function<void(sqlite3_stmt*)>& row_callback) const;

  int64_t lastInsertRowId() const;
  int changes() const;
  sqlite3* handle() const { return db_; }

 private:
  sqlite3* db_ = nullptr;
};

}  // namespace clinic::core
