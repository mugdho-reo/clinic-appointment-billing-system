#include <gtest/gtest.h>
#include <sqlite3.h>

#include <stdexcept>
#include <string>
#include <vector>

#include "clinic/core/Database.hpp"

namespace {

using clinic::core::Database;

TEST(DatabaseIntegrationTest, CreatesTableInsertsAndQueriesInMemory) {
  Database db(":memory:");
  db.execute("CREATE TABLE items (id INTEGER PRIMARY KEY AUTOINCREMENT, name TEXT NOT NULL);");
  db.executeParams("INSERT INTO items (name) VALUES (?);", {"Stethoscope"});
  EXPECT_EQ(db.lastInsertRowId(), 1);
  EXPECT_EQ(db.changes(), 1);

  std::vector<std::string> names;
  db.query("SELECT name FROM items WHERE id = ?;", {"1"}, [&](sqlite3_stmt* stmt) {
    const unsigned char* text = sqlite3_column_text(stmt, 0);
    names.emplace_back(text ? reinterpret_cast<const char*>(text) : "");
  });

  ASSERT_EQ(names.size(), 1u);
  EXPECT_EQ(names[0], "Stethoscope");
}

TEST(DatabaseIntegrationTest, InvalidSqlThrowsRuntimeError) {
  Database db(":memory:");
  EXPECT_THROW(db.execute("SELECT * FROM nonexistent_table;"), std::runtime_error);
}

}  // namespace
