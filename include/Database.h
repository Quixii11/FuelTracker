#pragma once

#include <sqlite3.h>

#include <string>

// RAII-обёртка над sqlite3_stmt.
// Подготовленный запрос освобождается в деструкторе, поэтому утечка
// SQLite-ресурса невозможна даже при выбросе исключения.
class Statement {
public:
    Statement(sqlite3* db, const std::string& sql);
    ~Statement();

    Statement(const Statement&) = delete;
    Statement& operator=(const Statement&) = delete;
    Statement(Statement&& other) noexcept;
    Statement& operator=(Statement&& other) noexcept;

    void bindText(int index, const std::string& value);
    void bindInt(int index, int value);
    void bindDouble(int index, double value);

    // Выполняет один шаг. Возвращает true, если получена строка.
    bool step();
    void reset();

    int columnInt(int index) const;
    double columnDouble(int index) const;
    std::string columnText(int index) const;

private:
    sqlite3_stmt* stmt_ = nullptr;
    void check(int result, const std::string& action) const;
};

// Владелец соединения с SQLite.
// RAII: открывает базу в конструкторе, закрывает в деструкторе.
// Копирование запрещено, чтобы два объекта не владели одним соединением.
class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;
    Database(Database&&) = delete;
    Database& operator=(Database&&) = delete;

    sqlite3* handle() const { return connection_; }

private:
    sqlite3* connection_ = nullptr;

    void createSchema();
};
