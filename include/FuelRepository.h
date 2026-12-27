#pragma once

#include "Database.h"
#include "FuelPurchase.h"

#include <optional>
#include <string>
#include <vector>

// Все SQL-запросы к покупкам собраны в одном классе.
// Меню работает только с его методами и не знает о SQLite.
class FuelRepository {
public:
    explicit FuelRepository(Database& database);

    void add(const FuelPurchase& purchase);

    std::vector<FuelPurchase> getAll() const;
    std::vector<FuelPurchase> findByDate(const std::string& isoDate) const;
    std::vector<FuelPurchase> findByFuelType(const std::string& type) const;
    std::vector<FuelPurchase> findByPrice(int minCents, int maxCents) const;

    std::vector<FuelPurchase> sortByDate() const;
    std::vector<FuelPurchase> sortByAmount() const;

    double calculateTotal() const;
    std::optional<FuelPurchase> findMaxPurchase() const;

    // Результат импорта старого fuel_data.txt.
    struct ImportResult {
        int imported = 0;
        int skippedInvalid = 0;
        int skippedDuplicates = 0;
    };

    // Импорт из текстового файла старого формата (ДД.ММ.ГГГГ Топливо Литры Цена).
    // Исходный файл не изменяется; уже существующие записи не дублируются.
    ImportResult importLegacyFile(const std::string& legacyFilePath);

private:
    static std::vector<FuelPurchase> readRows(Statement& stmt);
    bool hasSamePurchase(const FuelPurchase& purchase) const;

    Database& db_;
};
