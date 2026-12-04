#include "clinic/billing/SqliteBillingRepository.hpp"

#include <sqlite3.h>

#include <string>

namespace clinic::billing {

namespace {
std::string colText(sqlite3_stmt* stmt, int col) {
  const unsigned char* text = sqlite3_column_text(stmt, col);
  return text ? reinterpret_cast<const char*>(text) : "";
}

Invoice mapInvoice(sqlite3_stmt* stmt) {
  Invoice inv;
  inv.id = sqlite3_column_int(stmt, 0);
  inv.appointmentId = sqlite3_column_int(stmt, 1);
  inv.patientId = sqlite3_column_int(stmt, 2);
  inv.subtotal = sqlite3_column_double(stmt, 3);
  inv.discountAmount = sqlite3_column_double(stmt, 4);
  inv.totalAmount = sqlite3_column_double(stmt, 5);
  inv.discountType = colText(stmt, 6);
  inv.status = colText(stmt, 7);
  inv.createdAt = colText(stmt, 8);
  return inv;
}

Payment mapPayment(sqlite3_stmt* stmt) {
  Payment p;
  p.id = sqlite3_column_int(stmt, 0);
  p.invoiceId = sqlite3_column_int(stmt, 1);
  p.amount = sqlite3_column_double(stmt, 2);
  p.method = colText(stmt, 3);
  p.transactionRef = colText(stmt, 4);
  p.status = colText(stmt, 5);
  p.paidAt = colText(stmt, 6);
  return p;
}
}  // namespace

SqliteBillingRepository::SqliteBillingRepository(core::Database& db) : db_(db) {
  db_.execute(R"sql(
    CREATE TABLE IF NOT EXISTS invoices (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      appointment_id INTEGER NOT NULL,
      patient_id INTEGER NOT NULL,
      subtotal REAL NOT NULL,
      discount_amount REAL NOT NULL,
      total_amount REAL NOT NULL,
      discount_type TEXT NOT NULL,
      status TEXT NOT NULL DEFAULT 'unpaid',
      created_at TEXT NOT NULL,
      FOREIGN KEY (appointment_id) REFERENCES appointments(id) ON DELETE CASCADE,
      FOREIGN KEY (patient_id) REFERENCES patients(id) ON DELETE CASCADE
    );
    CREATE TABLE IF NOT EXISTS payments (
      id INTEGER PRIMARY KEY AUTOINCREMENT,
      invoice_id INTEGER NOT NULL,
      amount REAL NOT NULL,
      method TEXT NOT NULL,
      transaction_ref TEXT NOT NULL,
      status TEXT NOT NULL,
      paid_at TEXT NOT NULL,
      FOREIGN KEY (invoice_id) REFERENCES invoices(id) ON DELETE CASCADE
    );
  )sql");
}

Invoice SqliteBillingRepository::createInvoice(const Invoice& invoice) {
  db_.executeParams(
      "INSERT INTO invoices (appointment_id, patient_id, subtotal, discount_amount, "
      "total_amount, discount_type, status, created_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?);",
      {std::to_string(invoice.appointmentId), std::to_string(invoice.patientId),
       std::to_string(invoice.subtotal), std::to_string(invoice.discountAmount),
       std::to_string(invoice.totalAmount), invoice.discountType, invoice.status,
       invoice.createdAt});
  Invoice created = invoice;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::optional<Invoice> SqliteBillingRepository::findInvoiceById(int id) const {
  std::optional<Invoice> result;
  db_.query(
      "SELECT id, appointment_id, patient_id, subtotal, discount_amount, total_amount, "
      "discount_type, status, created_at FROM invoices WHERE id = ?;",
      {std::to_string(id)}, [&](sqlite3_stmt* stmt) { result = mapInvoice(stmt); });
  return result;
}

std::vector<Invoice> SqliteBillingRepository::findAllInvoices(std::optional<int> patient_id,
                                                              const std::string& status) const {
  std::string sql =
      "SELECT id, appointment_id, patient_id, subtotal, discount_amount, total_amount, "
      "discount_type, status, created_at FROM invoices WHERE 1=1";
  std::vector<std::string> params;
  if (patient_id.has_value()) {
    sql += " AND patient_id = ?";
    params.push_back(std::to_string(*patient_id));
  }
  if (!status.empty()) {
    sql += " AND status = ?";
    params.push_back(status);
  }
  sql += " ORDER BY id;";

  std::vector<Invoice> list;
  db_.query(sql, params, [&](sqlite3_stmt* stmt) { list.push_back(mapInvoice(stmt)); });
  return list;
}

bool SqliteBillingRepository::updateInvoiceStatus(int id, const std::string& status) {
  db_.executeParams("UPDATE invoices SET status = ? WHERE id = ?;", {status, std::to_string(id)});
  return db_.changes() > 0;
}

Payment SqliteBillingRepository::createPayment(const Payment& payment) {
  db_.executeParams(
      "INSERT INTO payments (invoice_id, amount, method, transaction_ref, status, paid_at) "
      "VALUES (?, ?, ?, ?, ?, ?);",
      {std::to_string(payment.invoiceId), std::to_string(payment.amount), payment.method,
       payment.transactionRef, payment.status, payment.paidAt});
  Payment created = payment;
  created.id = static_cast<int>(db_.lastInsertRowId());
  return created;
}

std::vector<Payment> SqliteBillingRepository::findPaymentsByInvoice(int invoice_id) const {
  std::vector<Payment> list;
  db_.query(
      "SELECT id, invoice_id, amount, method, transaction_ref, status, paid_at "
      "FROM payments WHERE invoice_id = ? ORDER BY id;",
      {std::to_string(invoice_id)}, [&](sqlite3_stmt* stmt) { list.push_back(mapPayment(stmt)); });
  return list;
}

}  // namespace clinic::billing
