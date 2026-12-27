#pragma once

#include "Database.h"
#include "User.h"

#include <optional>
#include <string>
#include <vector>

// Операции с пользователями и ролями отделены от покупок.
class UserRepository {
public:
    explicit UserRepository(Database& database);

    bool empty() const;
    std::optional<User> authenticate(const std::string& login,
                                     const std::string& password) const;
    void add(const User& user);
    std::vector<User> getAll() const;

private:
    Database& db_;
};
