#pragma once

#include "FuelRepository.h"
#include "UserRepository.h"

#include <optional>
#include <string>
#include <vector>

// Консольный интерфейс: авторизация, меню администратора и пользователя.
// Меню запрашивает данные через Input и вызывает методы репозиториев.
class Menu {
public:
    Menu(FuelRepository& fuelRepository,
         UserRepository& userRepository,
         std::string legacyFilePath = "fuel_data.txt");

    void run();

private:
    void createFirstAdmin();
    std::optional<int> login();
    void adminMenu();
    void userMenu();
    void handlePurchaseAction(int choice);

    void addPurchase();
    void showPurchases(const std::vector<FuelPurchase>& purchases,
                       const std::string& title);
    void findByDate();
    void filterByFuelType();
    void filterByPrice();
    void showTotal();
    void showMaxPurchase();
    void importLegacyData();

    void addUser();
    void showUsers();

    static void printHeader(const std::string& title);
    static bool waitForContinue();
    static void printPurchasesTable(const std::vector<FuelPurchase>& purchases);

    FuelRepository& fuelRepository_;
    UserRepository& userRepository_;
    std::string legacyFilePath_;
};
