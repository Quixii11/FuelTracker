#include "FuelRepository.h"

#include "Input.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {

bool parsePositiveDouble(const std::string& text, double& value) {
    std::istringstream stream(text);
    stream >> value;
    if (stream.fail()) {
        return false;
    }
    stream >> std::ws;
    return stream.eof() && std::isfinite(value) && value > 0.0;
}

} // namespace

FuelRepository::FuelRepository(Database& database) : db_(database) {}

void FuelRepository::add(const FuelPurchase& purchase) {
    if (!isValidIsoDate(purchase.date)) {
        throw std::invalid_argument("Некорректная дата (ожидается YYYY-MM-DD)");
    }
    if (purchase.fuelType.empty()) {
        throw std::invalid_argument("Марка топлива не может быть пустой");
    }
    if (!(purchase.amountLiters > 0.0) || !std::isfinite(purchase.amountLiters)) {
        throw std::invalid_argument("Количество литров должно быть положительным");
    }
    if (purchase.priceCents <= 0) {
        throw std::invalid_argument("Цена должна быть положительной");
    }

    // Параметры передаются через-bind, а не конкатенацией строки:
    // это защищает от SQL-инъекций и ошибок форматирования.
    Statement stmt(db_.handle(), R"(
        INSERT INTO fuel_purchases (purchase_date, fuel_type, amount_liters, price_cents)
        VALUES (?, ?, ?, ?);
    )");
    stmt.bindText(1, purchase.date);
    stmt.bindText(2, purchase.fuelType);
    stmt.bindDouble(3, purchase.amountLiters);
    stmt.bindInt(4, purchase.priceCents);
    stmt.step();
}

std::vector<FuelPurchase> FuelRepository::readRows(Statement& stmt) {
    std::vector<FuelPurchase> purchases;
    while (stmt.step()) {
        FuelPurchase purchase;
        purchase.id = stmt.columnInt(0);
        purchase.date = stmt.columnText(1);
        purchase.fuelType = stmt.columnText(2);
        purchase.amountLiters = stmt.columnDouble(3);
        purchase.priceCents = stmt.columnInt(4);
        purchases.push_back(std::move(purchase));
    }
    return purchases;
}

std::vector<FuelPurchase> FuelRepository::getAll() const {
    Statement stmt(db_.handle(),
                   "SELECT id, purchase_date, fuel_type, amount_liters, price_cents "
                   "FROM fuel_purchases ORDER BY id;");
    return readRows(stmt);
}

std::vector<FuelPurchase> FuelRepository::findByDate(const std::string& isoDate) const {
    if (!isValidIsoDate(isoDate)) {
        throw std::invalid_argument("Некорректная дата поиска");
    }
    Statement stmt(db_.handle(),
                   "SELECT id, purchase_date, fuel_type, amount_liters, price_cents "
                   "FROM fuel_purchases WHERE purchase_date = ? ORDER BY id;");
    stmt.bindText(1, isoDate);
    return readRows(stmt);
}

std::vector<FuelPurchase> FuelRepository::findByFuelType(const std::string& type) const {
    Statement stmt(db_.handle(),
                   "SELECT id, purchase_date, fuel_type, amount_liters, price_cents "
                   "FROM fuel_purchases WHERE fuel_type = ? ORDER BY id;");
    stmt.bindText(1, type);
    return readRows(stmt);
}

std::vector<FuelPurchase> FuelRepository::findByPrice(int minCents, int maxCents) const {
    if (minCents > maxCents) {
        throw std::invalid_argument("Минимальная цена не может быть больше максимальной");
    }
    Statement stmt(db_.handle(),
                   "SELECT id, purchase_date, fuel_type, amount_liters, price_cents "
                   "FROM fuel_purchases WHERE price_cents BETWEEN ? AND ? ORDER BY id;");
    stmt.bindInt(1, minCents);
    stmt.bindInt(2, maxCents);
    return readRows(stmt);
}

std::vector<FuelPurchase> FuelRepository::sortByDate() const {
    Statement stmt(db_.handle(),
                   "SELECT id, purchase_date, fuel_type, amount_liters, price_cents "
                   "FROM fuel_purchases ORDER BY purchase_date ASC, id ASC;");
    return readRows(stmt);
}

std::vector<FuelPurchase> FuelRepository::sortByAmount() const {
    Statement stmt(db_.handle(),
                   "SELECT id, purchase_date, fuel_type, amount_liters, price_cents "
                   "FROM fuel_purchases ORDER BY amount_liters ASC, id ASC;");
    return readRows(stmt);
}

double FuelRepository::calculateTotal() const {
    return calculateTotalCents(getAll()) / 100.0;
}

std::optional<FuelPurchase> FuelRepository::findMaxPurchase() const {
    const auto purchases = getAll();
    if (purchases.empty()) {
        return std::nullopt;
    }
    const auto it = std::max_element(
        purchases.begin(), purchases.end(),
        [](const FuelPurchase& a, const FuelPurchase& b) {
            return calculateCostCents(a) < calculateCostCents(b);
        });
    return *it;
}

bool FuelRepository::hasSamePurchase(const FuelPurchase& purchase) const {
    Statement stmt(db_.handle(),
                   "SELECT 1 FROM fuel_purchases "
                   "WHERE purchase_date = ? AND fuel_type = ? "
                   "AND amount_liters = ? AND price_cents = ? LIMIT 1;");
    stmt.bindText(1, purchase.date);
    stmt.bindText(2, purchase.fuelType);
    stmt.bindDouble(3, purchase.amountLiters);
    stmt.bindInt(4, purchase.priceCents);
    return stmt.step();
}

FuelRepository::ImportResult FuelRepository::importLegacyFile(
    const std::string& legacyFilePath) {
    if (!std::filesystem::exists(legacyFilePath)) {
        throw std::runtime_error("Файл '" + legacyFilePath + "' не найден");
    }

    std::ifstream file(legacyFilePath);
    if (!file) {
        throw std::runtime_error("Не удалось прочитать файл '" + legacyFilePath + "'");
    }

    ImportResult result;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream stream(line);
        std::string oldDate;
        std::string fuelType;
        std::string amountText;
        std::string priceText;
        std::string extra;

        if (!(stream >> oldDate >> fuelType >> amountText >> priceText) ||
            (stream >> extra)) {
            ++result.skippedInvalid;
            continue;
        }

        double amount = 0.0;
        int priceCents = 0;
        if (!isValidDate(oldDate) || !parsePositiveDouble(amountText, amount) ||
            !parsePriceToCents(priceText, priceCents)) {
            ++result.skippedInvalid;
            continue;
        }

        FuelPurchase purchase;
        purchase.date = dateToIso(oldDate);
        purchase.fuelType = fuelType;
        purchase.amountLiters = amount;
        purchase.priceCents = priceCents;

        // Проверка существующей записи делает повторный импорт идемпотентным.
        if (hasSamePurchase(purchase)) {
            ++result.skippedDuplicates;
            continue;
        }
        add(purchase);
        ++result.imported;
    }
    return result;
}
