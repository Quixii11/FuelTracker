#include "Menu.h"

#include "Input.h"

#include <cmath>
#include <cstdio>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace {

// Пауза и очистка экрана нужны только при интерактивном вводе с консоли.
// При перенаправлении потока (тесты, сценарии) лишние запросы не выводятся.
bool isInteractiveConsole() {
#ifdef _WIN32
    return isatty(_fileno(stdout)) != 0;
#else
    return isatty(STDOUT_FILENO) != 0;
#endif
}

void clearConsole() {
    if (!isInteractiveConsole()) {
        return;
    }
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info{};
    if (out != INVALID_HANDLE_VALUE && GetConsoleScreenBufferInfo(out, &info)) {
        const DWORD cells =
            static_cast<DWORD>(info.dwSize.X) * static_cast<DWORD>(info.dwSize.Y);
        DWORD written = 0;
        const COORD origin{0, 0};
        FillConsoleOutputCharacterA(out, ' ', cells, origin, &written);
        FillConsoleOutputAttribute(out, info.wAttributes, cells, origin, &written);
        SetConsoleCursorPosition(out, origin);
        return;
    }
#endif
    std::cout << "\033[2J\033[H" << std::flush;
}

// std::setw считает байты, а кириллица в UTF-8 занимает 2 байта на 1 символ
// в моноширинной консоли. Поэтому выравниваем таблицу по числу символов.
std::size_t visibleWidth(const std::string& text) {
    std::size_t width = 0;
    for (unsigned char ch : text) {
        if ((ch & 0xC0) != 0x80) {
            ++width; // Стартовый байт UTF-8 (ASCII или кириллица)
        }
    }
    return width;
}

std::string cell(const std::string& text, std::size_t width) {
    const std::size_t current = visibleWidth(text);
    if (current >= width) {
        return text + ' ';
    }
    return text + std::string(width - current, ' ');
}

void printPurchaseRow(const FuelPurchase& purchase) {
    std::ostringstream amount;
    amount << purchase.amountLiters;
    std::cout << cell(std::to_string(purchase.id), 4)
              << cell(dateToDisplay(purchase.date), 13)
              << cell(purchase.fuelType, 12)
              << cell(amount.str(), 9)
              << cell(formatRubles(purchase.priceCents), 9)
              << formatRubles(calculateCostCents(purchase)) << '\n';
}

std::optional<std::string> readNonEmptyLine(const std::string& prompt) {
    for (;;) {
        std::cout << prompt;
        const auto line = readLine();
        if (!line) {
            return std::nullopt;
        }
        const auto first = line->find_first_not_of(" \t");
        const auto last = line->find_last_not_of(" \t");
        if (first != std::string::npos) {
            return line->substr(first, last - first + 1);
        }
        std::cout << "Ошибка! Значение не может быть пустым.\n";
    }
}

} // namespace

Menu::Menu(FuelRepository& fuelRepository,
           UserRepository& userRepository,
           std::string legacyFilePath)
    : fuelRepository_(fuelRepository),
      userRepository_(userRepository),
      legacyFilePath_(std::move(legacyFilePath)) {}

void Menu::run() {
    clearConsole();
    // Администратор создаётся только один раз, когда таблица пользователей пуста.
    // Фиктивные учётные записи при каждом запуске не добавляются.
    if (userRepository_.empty()) {
        createFirstAdmin();
    }
    const auto role = login();
    if (!role) {
        std::cout << "Ввод завершён. Выход.\n";
        return;
    }
    if (*role == 1) {
        adminMenu();
    } else {
        userMenu();
    }
}

void Menu::createFirstAdmin() {
    std::cout << "Учётные записи отсутствуют. Создайте первого администратора.\n\n";
    const auto loginName = readNonEmptyLine("Введите логин администратора: ");
    if (!loginName) {
        return;
    }
    const auto password = readNonEmptyLine("Введите пароль администратора: ");
    if (!password) {
        return;
    }
    try {
        User admin;
        admin.login = *loginName;
        admin.password = *password;
        admin.role = 1;
        userRepository_.add(admin);
        std::cout << "\nАдминистратор '" << admin.login << "' создан.\n";
    } catch (const std::exception& e) {
        std::cout << "Ошибка создания администратора: " << e.what() << '\n';
    }
}

std::optional<int> Menu::login() {
    for (;;) {
        const auto loginName = readNonEmptyLine("Введите логин: ");
        if (!loginName) {
            return std::nullopt;
        }
        const auto password = readNonEmptyLine("Введите пароль: ");
        if (!password) {
            return std::nullopt;
        }
        try {
            const auto user = userRepository_.authenticate(*loginName, *password);
            if (user) {
                std::cout << "\nВход выполнен успешно!\n";
                return user->role;
            }
        } catch (const std::exception& e) {
            std::cout << "Ошибка авторизации: " << e.what() << '\n';
            return std::nullopt;
        }
        std::cout << "\nНеверный логин или пароль.\n";
    }
}

void Menu::printHeader(const std::string& title) {
    clearConsole();
    std::cout << "==================== FuelTracker ====================\n"
              << title << '\n'
              << "----------------------------------------------------\n";
}

bool Menu::waitForContinue() {
    std::cout << "\n" << std::string(54, '-') << '\n';
    if (!isInteractiveConsole()) {
        return true;
    }
    std::cout << "Нажмите Enter, чтобы продолжить...";
    std::cout.flush();
    std::string ignored;
    return static_cast<bool>(std::getline(std::cin, ignored));
}

void Menu::adminMenu() {
    for (;;) {
        printHeader("Меню администратора:\n"
                    "1. Добавить покупку\n"
                    "2. Показать все покупки\n"
                    "3. Найти по дате\n"
                    "4. Сортировать по дате\n"
                    "5. Сортировать по количеству\n"
                    "6. Фильтровать по марке топлива\n"
                    "7. Фильтровать по цене\n"
                    "8. Общая стоимость\n"
                    "9. Максимальная покупка\n"
                    "10. Добавить учётную запись\n"
                    "11. Показать все учётные записи\n"
                    "12. Импорт из fuel_data.txt\n"
                    "0. Выход");
        const auto choice = readMenuChoice(0, 12);
        if (!choice || *choice == 0) {
            std::cout << "Выход из меню администратора.\n";
            return;
        }
        if (*choice <= 9) {
            handlePurchaseAction(*choice);
        } else {
            try {
                switch (*choice) {
                    case 10: addUser(); break;
                    case 11: showUsers(); break;
                    case 12: importLegacyData(); break;
                }
            } catch (const std::exception& e) {
                std::cout << "Ошибка: " << e.what() << '\n';
            }
        }
        if (!waitForContinue()) {
            return;
        }
    }
}

void Menu::userMenu() {
    for (;;) {
        printHeader("Меню пользователя:\n"
                    "1. Показать все покупки\n"
                    "2. Найти по дате\n"
                    "3. Сортировать по дате\n"
                    "4. Сортировать по количеству\n"
                    "5. Фильтровать по марке топлива\n"
                    "6. Фильтровать по цене\n"
                    "7. Общая стоимость\n"
                    "8. Максимальная покупка\n"
                    "0. Выход");
        const auto choice = readMenuChoice(0, 8);
        if (!choice || *choice == 0) {
            std::cout << "Выход из меню пользователя.\n";
            return;
        }
        // В пользовательском меню пункт 1 — просмотр, а не добавление,
        // как и в исходной курсовой.
        handlePurchaseAction(*choice + 1);
        if (!waitForContinue()) {
            return;
        }
    }
}

void Menu::handlePurchaseAction(int choice) {
    try {
        switch (choice) {
            case 1: addPurchase(); break;
            case 2: showPurchases(fuelRepository_.getAll(), "Список всех записей:"); break;
            case 3: findByDate(); break;
            case 4: showPurchases(fuelRepository_.sortByDate(),
                                  "Записи, отсортированные по дате:"); break;
            case 5: showPurchases(fuelRepository_.sortByAmount(),
                                  "Записи, отсортированные по количеству литров:"); break;
            case 6: filterByFuelType(); break;
            case 7: filterByPrice(); break;
            case 8: showTotal(); break;
            case 9: showMaxPurchase(); break;
            default: std::cout << "Некорректный выбор.\n"; break;
        }
    } catch (const std::exception& e) {
        std::cout << "Ошибка: " << e.what() << '\n';
    }
}

void Menu::addPurchase() {
    const auto date = readDate();
    if (!date) { return; }
    const auto fuelType = readFuelType();
    if (!fuelType) { return; }
    const auto amount = readPositiveAmount();
    if (!amount) { return; }
    const auto priceCents = readPriceInCents();
    if (!priceCents) { return; }

    FuelPurchase purchase;
    purchase.date = *date;
    purchase.fuelType = *fuelType;
    purchase.amountLiters = *amount;
    purchase.priceCents = *priceCents;

    fuelRepository_.add(purchase);
    std::cout << "\nПокупка успешно сохранена.\n";
}

void Menu::printPurchasesTable(const std::vector<FuelPurchase>& purchases) {
    std::cout << cell("ID", 4)
              << cell("Дата", 13)
              << cell("Топливо", 12)
              << cell("Литры", 9)
              << cell("Цена", 9)
              << "Стоимость\n";
    for (const FuelPurchase& purchase : purchases) {
        printPurchaseRow(purchase);
    }
}

void Menu::showPurchases(const std::vector<FuelPurchase>& purchases,
                         const std::string& title) {
    if (purchases.empty()) {
        std::cout << "\nЗаписи отсутствуют.\n";
        return;
    }
    std::cout << '\n' << title << '\n';
    printPurchasesTable(purchases);
}

void Menu::findByDate() {
    const auto isoDate = readDate();
    if (!isoDate) { return; }
    showPurchases(fuelRepository_.findByDate(*isoDate),
                  "Покупки за " + dateToDisplay(*isoDate) + ":");
}

void Menu::filterByFuelType() {
    const auto type = readFuelType();
    if (!type) { return; }
    showPurchases(fuelRepository_.findByFuelType(*type),
                  "Покупки марки '" + *type + "':");
}

void Menu::filterByPrice() {
    const auto minPrice = readPriceInCents();
    if (!minPrice) { return; }
    const auto maxPrice = readPriceInCents();
    if (!maxPrice) { return; }
    if (*minPrice > *maxPrice) {
        std::cout << "\nОшибка ввода: минимальная цена больше максимальной.\n";
        return;
    }
    showPurchases(fuelRepository_.findByPrice(*minPrice, *maxPrice),
                  "Покупки в диапазоне цен от " + formatRubles(*minPrice) +
                  " до " + formatRubles(*maxPrice) + " руб.:");
}

void Menu::showTotal() {
    std::cout << "\nОбщая стоимость покупок: "
              << formatRubles(static_cast<int>(
                     std::llround(fuelRepository_.calculateTotal() * 100.0)))
              << " руб.\n";
}

void Menu::showMaxPurchase() {
    const auto maxPurchase = fuelRepository_.findMaxPurchase();
    if (!maxPurchase) {
        std::cout << "\nНет записей для анализа.\n";
        return;
    }
    std::cout << "\nМаксимальная покупка:\n";
    printPurchaseRow(*maxPurchase);
}

void Menu::importLegacyData() {
    const auto result = fuelRepository_.importLegacyFile(legacyFilePath_);
    std::cout << "\nИмпорт завершён: добавлено " << result.imported
              << ", пропущено некорректных строк " << result.skippedInvalid
              << ", пропущено дубликатов " << result.skippedDuplicates << ".\n";
}

void Menu::addUser() {
    const auto loginName = readNonEmptyLine("Введите логин: ");
    if (!loginName) { return; }
    const auto password = readNonEmptyLine("Введите пароль: ");
    if (!password) { return; }
    const auto role = readMenuChoice(
        0, 1, std::cin, "Выберите роль (0 - пользователь, 1 - администратор): ");
    if (!role) { return; }

    User user;
    user.login = *loginName;
    user.password = *password;
    user.role = *role;
    userRepository_.add(user);
    std::cout << "\nУчётная запись '" << user.login << "' успешно добавлена (роль: "
              << (user.role == 1 ? "Администратор" : "Пользователь") << ").\n";
}

void Menu::showUsers() {
    const auto users = userRepository_.getAll();
    if (users.empty()) {
        std::cout << "\nНет учётных записей.\n";
        return;
    }
    std::cout << "\nСписок учётных записей:\n";
    for (const User& user : users) {
        std::cout << "Логин: " << user.login
                  << ", Роль: " << (user.role == 1 ? "Администратор" : "Пользователь")
                  << '\n';
    }
}
