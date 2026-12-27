#pragma once

#include <string>

// Учётная запись пользователя.
// role: 0 = обычный пользователь, 1 = администратор (как в исходной курсовой).
struct User {
    int id = 0;
    std::string login;
    std::string password;
    int role = 0;
};
