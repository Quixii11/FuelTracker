#include "UserRepository.h"

#include <stdexcept>
#include <utility>

UserRepository::UserRepository(Database& database) : db_(database) {}

bool UserRepository::empty() const {
    Statement stmt(db_.handle(), "SELECT COUNT(*) FROM users;");
    stmt.step();
    return stmt.columnInt(0) == 0;
}

std::optional<User> UserRepository::authenticate(const std::string& login,
                                                 const std::string& password) const {
    Statement stmt(db_.handle(),
                   "SELECT id, login, password, role FROM users "
                   "WHERE login = ? AND password = ?;");
    stmt.bindText(1, login);
    stmt.bindText(2, password);
    if (!stmt.step()) {
        return std::nullopt;
    }
    User user;
    user.id = stmt.columnInt(0);
    user.login = stmt.columnText(1);
    user.password = stmt.columnText(2);
    user.role = stmt.columnInt(3);
    return user;
}

void UserRepository::add(const User& user) {
    if (user.login.empty() || user.password.empty() ||
        (user.role != 0 && user.role != 1)) {
        throw std::invalid_argument("Некорректные данные учётной записи");
    }
    Statement stmt(db_.handle(),
                   "INSERT INTO users (login, password, role) VALUES (?, ?, ?);");
    stmt.bindText(1, user.login);
    stmt.bindText(2, user.password);
    stmt.bindInt(3, user.role);
    stmt.step();
}

std::vector<User> UserRepository::getAll() const {
    Statement stmt(db_.handle(), "SELECT id, login, password, role FROM users ORDER BY id;");
    std::vector<User> users;
    while (stmt.step()) {
        User user;
        user.id = stmt.columnInt(0);
        user.login = stmt.columnText(1);
        user.password = stmt.columnText(2);
        user.role = stmt.columnInt(3);
        users.push_back(std::move(user));
    }
    return users;
}
