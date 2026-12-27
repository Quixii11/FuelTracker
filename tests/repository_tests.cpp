#include "Database.h"
#include "FuelPurchase.h"
#include "FuelRepository.h"
#include "UserRepository.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void check(bool condition, const std::string& name, int line) {
    if (!condition) {
        std::cerr << "FAIL (line " << line << "): " << name << '\n';
        ++failures;
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

bool near(double a, double b) {
    return std::fabs(a - b) < 1e-6;
}

std::filesystem::path tempPath(const std::string& name) {
    return std::filesystem::temp_directory_path() / ("fuel_tracker_test_" + name);
}

void removeIfExists(const std::filesystem::path& path) {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
}

FuelPurchase makePurchase(const std::string& date, const std::string& type,
                          double amount, int priceCents) {
    FuelPurchase p;
    p.date = date;
    p.fuelType = type;
    p.amountLiters = amount;
    p.priceCents = priceCents;
    return p;
}

} // namespace

int main() {
    const auto dir = tempPath("dir");
    const auto dbPath = dir / "test.db";
    const auto legacyPath = tempPath("fuel_data.txt");
    removeIfExists(dir);
    removeIfExists(legacyPath);

    try {
        {
            Database db(dbPath.string());
            FuelRepository repo(db);
            UserRepository users(db);

            // Пустая таблица
            CHECK(repo.getAll().empty());
            CHECK(near(repo.calculateTotal(), 0.0));
            CHECK(!repo.findMaxPurchase().has_value());
            CHECK(users.empty());

            // Добавление одной покупки
            repo.add(makePurchase("2026-12-25", "АИ-95", 40.0, 245));
            CHECK(repo.getAll().size() == 1);
            CHECK(calculateCostCents(repo.getAll()[0]) == 9800);

            // Добавление ещё двух покупок (данные из ТЗ)
            repo.add(makePurchase("2026-12-26", "АИ-92", 30.0, 230));
            repo.add(makePurchase("2026-12-27", "АИ-95", 20.0, 250));
            const auto all = repo.getAll();
            CHECK(all.size() == 3);
            CHECK(calculateCostCents(all[0]) == 9800);
            CHECK(calculateCostCents(all[1]) == 6900);
            CHECK(calculateCostCents(all[2]) == 5000);
            CHECK(near(repo.calculateTotal(), 217.0));

            // Поиск по дате
            CHECK(repo.findByDate("2026-12-25").size() == 1);
            CHECK(repo.findByDate("2026-12-25")[0].fuelType == "АИ-95");
            CHECK(repo.findByDate("2026-01-01").empty());

            // Фильтрация по марке
            CHECK(repo.findByFuelType("АИ-95").size() == 2);
            CHECK(repo.findByFuelType("АИ-92").size() == 1);
            CHECK(repo.findByFuelType("ДТ").empty());

            // Фильтрация по цене (включительно)
            CHECK(repo.findByPrice(230, 245).size() == 2);
            CHECK(repo.findByPrice(250, 250).size() == 1);
            CHECK(repo.findByPrice(300, 400).empty());
            bool threwOnBadRange = false;
            try {
                repo.findByPrice(300, 200);
            } catch (const std::invalid_argument&) {
                threwOnBadRange = true;
            }
            CHECK(threwOnBadRange);

            // Сортировка
            const auto byDate = repo.sortByDate();
            CHECK(byDate.size() == 3 && byDate[0].date == "2026-12-25" &&
                  byDate[2].date == "2026-12-27");
            const auto byAmount = repo.sortByAmount();
            CHECK(byAmount.size() == 3 && byAmount[0].amountLiters == 20.0 &&
                  byAmount[2].amountLiters == 40.0);

            // Максимальная покупка по стоимости, а не по литрам
            const auto maxPurchase = repo.findMaxPurchase();
            CHECK(maxPurchase.has_value());
            CHECK(calculateCostCents(*maxPurchase) == 9800);
            CHECK(maxPurchase->date == "2026-12-25");

            // Дробный объём и округление до копеек
            repo.add(makePurchase("2026-12-28", "АИ-95", 10.5, 245));
            CHECK(calculateCostCents(repo.getAll()[3]) == 2573); // 10.5 * 245 = 2572.5

            // Пользователи и роли
            User admin;
            admin.login = "admin";
            admin.password = "1234";
            admin.role = 1;
            User regular;
            regular.login = "user";
            regular.password = "pass";
            regular.role = 0;
            users.add(admin);
            users.add(regular);
            CHECK(!users.empty());
            CHECK(users.getAll().size() == 2);
            const auto auth = users.authenticate("admin", "1234");
            CHECK(auth && auth->role == 1);
            CHECK(!users.authenticate("admin", "wrong").has_value());
            CHECK(!users.authenticate("ghost", "pass").has_value());
        }

        // Сохранение между запусками: закрываем соединение и открываем заново.
        {
            Database db(dbPath.string());
            FuelRepository repo(db);
            UserRepository users(db);
            CHECK(repo.getAll().size() == 4);
            CHECK(near(repo.calculateTotal(), 217.0 + 25.73));
            CHECK(users.authenticate("user", "pass") &&
                  users.authenticate("user", "pass")->role == 0);
        }

        // Импорт старого формата и защита от дубликатов при повторном импорте.
        {
            std::ofstream legacy(legacyPath);
            legacy << "25.12.2026 АИ-95 40 2.45\n"
                   << "26.12.2026 АИ-92 30 2.30\n"
                   << "99.99.2026 АИ-95 10 2.00\n"
                   << "broken line\n"
                   << "28.12.2026 АИ-98 15 2.70\n";
        }
        {
            Database db(dbPath.string());
            FuelRepository repo(db);
            const auto first = repo.importLegacyFile(legacyPath.string());
            CHECK(first.imported == 1);
            CHECK(first.skippedInvalid == 2);
            CHECK(first.skippedDuplicates == 2); // 25.12 и 26.12 уже есть в базе

            const auto second = repo.importLegacyFile(legacyPath.string());
            CHECK(second.imported == 0);
            CHECK(second.skippedInvalid == 2);
            CHECK(second.skippedDuplicates == 3);
            CHECK(repo.getAll().size() == 5);

            // Исходный файл не изменён
            std::ifstream checkLegacy(legacyPath);
            std::string line;
            int lineCount = 0;
            while (std::getline(checkLegacy, line)) {
                ++lineCount;
            }
            CHECK(lineCount == 5);
        }
    } catch (const std::exception& e) {
        std::cerr << "EXCEPTION: " << e.what() << '\n';
        ++failures;
    }

    removeIfExists(dir);
    removeIfExists(legacyPath);

    if (failures == 0) {
        std::cout << "repository_tests: all passed\n";
    }
    return failures == 0 ? 0 : 1;
}
