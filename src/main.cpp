#include "Database.h"
#include "FuelRepository.h"
#include "Menu.h"
#include "UserRepository.h"

#include <exception>
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

int main() {
#ifdef _WIN32
    // Исходники и консольные сообщения используют UTF-8.
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    try {
        Database db("data/fuel_tracker.db");

        FuelRepository fuelRepository(db);
        UserRepository userRepository(db);

        Menu menu(fuelRepository, userRepository);
        menu.run();
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }

    return 0;
}
