#include "FuelPurchase.h"

#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>

int calculateCostCents(const FuelPurchase& purchase) {
    const long long cost = std::llround(
        purchase.amountLiters * static_cast<double>(purchase.priceCents));
    if (cost > std::numeric_limits<int>::max() ||
        cost < std::numeric_limits<int>::min()) {
        throw std::overflow_error("Стоимость покупки слишком велика");
    }
    return static_cast<int>(cost);
}

int calculateTotalCents(const std::vector<FuelPurchase>& purchases) {
    // Суммируем целые копейки, чтобы не накапливать ошибку double.
    long long total = 0;
    for (const FuelPurchase& purchase : purchases) {
        total += calculateCostCents(purchase);
    }
    if (total > std::numeric_limits<int>::max() ||
        total < std::numeric_limits<int>::min()) {
        throw std::overflow_error("Общая стоимость слишком велика");
    }
    return static_cast<int>(total);
}

std::string formatRubles(int cents) {
    const long long value = cents;
    const long long absValue = value < 0 ? -value : value;
    std::ostringstream out;
    if (value < 0) {
        out << '-';
    }
    out << (absValue / 100) << '.' << std::setw(2) << std::setfill('0')
        << (absValue % 100);
    return out.str();
}
