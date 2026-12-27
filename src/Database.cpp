#include "Database.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

void checkResult(int result, sqlite3* db, const std::string& action) {
    if (result != SQLITE_OK && result != SQLITE_DONE && result != SQLITE_ROW) {
        const char* message = db ? sqlite3_errmsg(db) : "unknown SQLite error";
        throw std::runtime_error("SQLite (" + action + "): " + message);
    }
}

} // namespace

Statement::Statement(sqlite3* db, const std::string& sql) {
    checkResult(sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt_, nullptr),
                db, "prepare: " + sql);
}

Statement::~Statement() {
    if (stmt_) {
        sqlite3_finalize(stmt_);
    }
}

Statement::Statement(Statement&& other) noexcept : stmt_(other.stmt_) {
    other.stmt_ = nullptr;
}

Statement& Statement::operator=(Statement&& other) noexcept {
    if (this != &other) {
        if (stmt_) {
            sqlite3_finalize(stmt_);
        }
        stmt_ = other.stmt_;
        other.stmt_ = nullptr;
    }
    return *this;
}

void Statement::check(int result, const std::string& action) const {
    // sqlite3_stmt хранит указатель на соединение, поэтому ошибку можно
    // получить через sqlite3_db_handle(stmt_).
    checkResult(result, stmt_ ? sqlite3_db_handle(stmt_) : nullptr, action);
}

void Statement::bindText(int index, const std::string& value) {
    check(sqlite3_bind_text(stmt_, index, value.c_str(),
                            static_cast<int>(value.size()), SQLITE_TRANSIENT),
          "bindText");
}

void Statement::bindInt(int index, int value) {
    check(sqlite3_bind_int(stmt_, index, value), "bindInt");
}

void Statement::bindDouble(int index, double value) {
    check(sqlite3_bind_double(stmt_, index, value), "bindDouble");
}

bool Statement::step() {
    const int result = sqlite3_step(stmt_);
    check(result, "step");
    return result == SQLITE_ROW;
}

void Statement::reset() {
    check(sqlite3_reset(stmt_), "reset");
}

int Statement::columnInt(int index) const {
    return sqlite3_column_int(stmt_, index);
}

double Statement::columnDouble(int index) const {
    return sqlite3_column_double(stmt_, index);
}

std::string Statement::columnText(int index) const {
    const auto* text = sqlite3_column_text(stmt_, index);
    return text ? reinterpret_cast<const char*>(text) : "";
}

Database::Database(const std::string& path) {
    const std::filesystem::path dbPath(path);
    if (dbPath.has_parent_path()) {
        std::filesystem::create_directories(dbPath.parent_path());
    }

    const int result = sqlite3_open_v2(
        path.c_str(), &connection_,
        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);

    if (result != SQLITE_OK) {
        const std::string message = connection_ ? sqlite3_errmsg(connection_) : "cannot open";
        if (connection_) {
            sqlite3_close(connection_);
            connection_ = nullptr;
        }
        throw std::runtime_error("Не удалось открыть базу '" + path + "': " + message);
    }

    sqlite3_busy_timeout(connection_, 5000);
    createSchema();
}

Database::~Database() {
    if (connection_) {
        sqlite3_close(connection_);
    }
}

void Database::createSchema() {
    // IF NOT EXISTS позволяет повторно запускать программу без потери данных.
    Statement purchases(connection_, R"(
        CREATE TABLE IF NOT EXISTS fuel_purchases (
            id INTEGER PRIMARY KEY,
            purchase_date TEXT NOT NULL,
            fuel_type TEXT NOT NULL,
            amount_liters REAL NOT NULL CHECK (amount_liters > 0),
            price_cents INTEGER NOT NULL CHECK (price_cents > 0)
        );
    )");
    purchases.step();

    // Индекс ускоряет поиск и сортировку по дате.
    Statement dateIndex(connection_, R"(
        CREATE INDEX IF NOT EXISTS idx_purchase_date
        ON fuel_purchases(purchase_date);
    )");
    dateIndex.step();

    // Индекс ускоряет фильтрацию по марке топлива.
    Statement typeIndex(connection_, R"(
        CREATE INDEX IF NOT EXISTS idx_fuel_type
        ON fuel_purchases(fuel_type);
    )");
    typeIndex.step();

    Statement users(connection_, R"(
        CREATE TABLE IF NOT EXISTS users (
            id INTEGER PRIMARY KEY,
            login TEXT NOT NULL UNIQUE,
            password TEXT NOT NULL,
            role INTEGER NOT NULL CHECK (role IN (0, 1))
        );
    )");
    users.step();
}
