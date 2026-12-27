#pragma once

#include <string>
#include <vector>

// Одна покупка топлива.
// Дата хранится в ISO-формате (YYYY-MM-DD), чтобы её можно было
// сравнивать и сортировать лексикографически прямо в SQL.
struct FuelPurchase {
    int id = 0;                // Присваивается SQLite (PRIMARY KEY)
    std::string date;          // YYYY-MM-DD
    std::string fuelType;      // Марка топлива, например "АИ-95"
    double amountLiters = 0.0; // Объём в литрах (может быть дробным)
    int priceCents = 0;        // Цена за литр в копейках (245 = 2.45 руб.)
};

// Стоимость одной покупки в копейках.
// amountLiters * priceCents уже даёт копейки: 40 л * 245 коп. = 9800 коп. = 98.00 руб.
// Для дробного объёма результат округляется до ближайшей копейки
// по правилу "половина вверх по модулю" (std::llround).
int calculateCostCents(const FuelPurchase& purchase);

// Сумма стоимостей всех покупок в копейках.
int calculateTotalCents(const std::vector<FuelPurchase>& purchases);

// Форматирование копеек для вывода: 9800 -> "98.00".
std::string formatRubles(int cents);
