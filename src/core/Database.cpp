#include "clinic/core/Database.hpp"

#include <sqlite3.h>

#include <stdexcept>
#include <string>

namespace clinic::core {

namespace {
class StmtGuard {
 public:
  StmtGuard(sqlite3* db, const std::string& sql) {
    if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt_, nullptr) != SQLITE_OK) {
      throw std::runtime_error(std::string("SQLite prepare failed: ") + sqlite3_errmsg(db));
    }
  }
  ~StmtGuard() {
    if (stmt_ != nullptr) {
      sqlite3_finalize(stmt_);
    }
  }
  StmtGuard(const StmtGuard&) = delete;
  StmtGuard& operator=(const StmtGuard&) = delete;

  sqlite3_stmt* get() const { return stmt_; }

 private:
  sqlite3_stmt* stmt_ = nullptr;
};

void bindParams(sqlite3* db, sqlite3_stmt* stmt, const std::vector<std::string>& params) {
  for (size_t i = 0; i < params.size(); ++i) {
    const int idx = static_cast<int>(i + 1);
    if (sqlite3_bind_text(stmt, idx, params[i].c_str(), static_cast<int>(params[i].size()),
                          SQLITE_TRANSIENT) != SQLITE_OK) {
      throw std::runtime_error(std::string("SQLite bind failed: ") + sqlite3_errmsg(db));
    }
  }
}
}  // namespace

Database::Database(const std::string& path) {
  if (sqlite3_open(path.c_str(), &db_) != SQLITE_OK) {
    std::string err = db_ ? sqlite3_errmsg(db_) : "unknown error";
    if (db_) {
      sqlite3_close(db_);
      db_ = nullptr;
    }
    throw std::runtime_error("Failed to open SQLite database: " + err);
  }
  execute("PRAGMA foreign_keys = ON;");
}

Database::~Database() {
  if (db_ != nullptr) {
    sqlite3_close(db_);
    db_ = nullptr;
  }
}

void Database::execute(const std::string& sql) {
  char* err_msg = nullptr;
  const int rc = sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err_msg);
  if (rc != SQLITE_OK) {
    std::string msg = err_msg ? err_msg : sqlite3_errmsg(db_);
    if (err_msg) {
      sqlite3_free(err_msg);
    }
    throw std::runtime_error("SQLite execute failed: " + msg);
  }
}

void Database::executeParams(const std::string& sql, const std::vector<std::string>& params) {
  StmtGuard guard(db_, sql);
  bindParams(db_, guard.get(), params);
  const int rc = sqlite3_step(guard.get());
  if (rc != SQLITE_DONE && rc != SQLITE_ROW) {
    throw std::runtime_error(std::string("SQLite step failed: ") + sqlite3_errmsg(db_));
  }
}

void Database::query(const std::string& sql, const std::vector<std::string>& params,
                     const std::function<void(sqlite3_stmt*)>& row_callback) const {
  StmtGuard guard(db_, sql);
  bindParams(db_, guard.get(), params);
  while (true) {
    const int rc = sqlite3_step(guard.get());
    if (rc == SQLITE_ROW) {
      row_callback(guard.get());
    } else if (rc == SQLITE_DONE) {
      break;
    } else {
      throw std::runtime_error(std::string("SQLite query failed: ") + sqlite3_errmsg(db_));
    }
  }
}

int64_t Database::lastInsertRowId() const {
  return sqlite3_last_insert_rowid(db_);
}

int Database::changes() const {
  return sqlite3_changes(db_);
}

}  // namespace clinic::core
