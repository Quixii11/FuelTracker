#include "Input.h"

#include <cctype>
#include <cmath>
#include <iostream>
#include <limits>
#include <sstream>

namespace {

bool isDigits(const std::string& text, std::size_t start, std::size_t count) {
    if (start + count > text.size()) {
        return false;
    }
    for (std::size_t i = start; i < start + count; ++i) {
        if (!std::isdigit(static_cast<unsigned char>(text[i]))) {
            return false;
        }
    }
    return true;
}

int toInt(const std::string& text, std::size_t start, std::size_t count) {
    return std::stoi(text.substr(start, count));
}

bool isLeapYear(int year) {
    return (year % 400 == 0) || (year % 100 != 0 && year % 4 == 0);
}

int daysInMonth(int month, int year) {
    static const int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return days[month];
}

// Читает одну строку и разбирает число без "хвоста" из лишних символов.
bool parseDoubleLine(const std::string& line, double& value) {
    std::string normalized = line;
    for (char& ch : normalized) {
        if (ch == ',') {
            ch = '.';
        }
    }
    std::istringstream stream(normalized);
    stream >> value;
    if (stream.fail()) {
        return false;
    }
    stream >> std::ws;
    return stream.eof();
}

} // namespace

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[2] != '.' || date[5] != '.' ||
        !isDigits(date, 0, 2) || !isDigits(date, 3, 2) || !isDigits(date, 6, 4)) {
        return false;
    }
    const int day = toInt(date, 0, 2);
    const int month = toInt(date, 3, 2);
    const int year = toInt(date, 6, 4);
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }
    return day >= 1 && day <= daysInMonth(month, year);
}

bool isValidIsoDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-' ||
        !isDigits(date, 0, 4) || !isDigits(date, 5, 2) || !isDigits(date, 8, 2)) {
        return false;
    }
    const int year = toInt(date, 0, 4);
    const int month = toInt(date, 5, 2);
    const int day = toInt(date, 8, 2);
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }
    return day >= 1 && day <= daysInMonth(month, year);
}

std::string dateToIso(const std::string& date) {
    return date.substr(6, 4) + "-" + date.substr(3, 2) + "-" + date.substr(0, 2);
}

std::string dateToDisplay(const std::string& isoDate) {
    if (isoDate.size() != 10) {
        return isoDate;
    }
    return isoDate.substr(8, 2) + "." + isoDate.substr(5, 2) + "." +
           isoDate.substr(0, 4);
}

bool parsePriceToCents(const std::string& text, int& cents) {
    std::string normalized = text;
    for (char& ch : normalized) {
        if (ch == ',') {
            ch = '.';
        }
    }
    std::istringstream stream(normalized);
    double rubles = 0.0;
    stream >> rubles;
    if (stream.fail()) {
        return false;
    }
    stream >> std::ws;
    if (!stream.eof() || !std::isfinite(rubles) || rubles <= 0.0) {
        return false;
    }
    const long long value = std::llround(rubles * 100.0);
    if (value <= 0 || value > std::numeric_limits<int>::max()) {
        return false;
    }
    cents = static_cast<int>(value);
    return true;
}

std::optional<std::string> readLine(std::istream& in) {
    std::string line;
    if (!std::getline(in, line)) {
        return std::nullopt;
    }
    return line;
}

std::optional<std::string> readDate(std::istream& in) {
    for (;;) {
        std::cout << "Введите дату (ДД.ММ.ГГГГ): ";
        const auto line = readLine(in);
        if (!line) {
            return std::nullopt;
        }
        if (isValidDate(*line)) {
            return dateToIso(*line);
        }
        std::cout << "Ошибка! Дата должна быть корректной и иметь формат ДД.ММ.ГГГГ.\n";
    }
}

std::optional<std::string> readFuelType(std::istream& in) {
    for (;;) {
        std::cout << "Введите марку топлива: ";
        const auto line = readLine(in);
        if (!line) {
            return std::nullopt;
        }
        std::string value = *line;
        // Убираем возможные пробелы по краям.
        const auto first = value.find_first_not_of(" \t");
        const auto last = value.find_last_not_of(" \t");
        if (first != std::string::npos) {
            value = value.substr(first, last - first + 1);
        }
        if (!value.empty()) {
            return value;
        }
        std::cout << "Ошибка! Марка топлива не может быть пустой.\n";
    }
}

std::optional<double> readPositiveAmount(std::istream& in) {
    for (;;) {
        std::cout << "Введите количество литров: ";
        const auto line = readLine(in);
        if (!line) {
            return std::nullopt;
        }
        double amount = 0.0;
        if (parseDoubleLine(*line, amount) && std::isfinite(amount) && amount > 0.0) {
            return amount;
        }
        std::cout << "Ошибка! Введите положительное число.\n";
    }
}

std::optional<int> readPriceInCents(std::istream& in) {
    for (;;) {
        std::cout << "Введите цену за литр (руб.): ";
        const auto line = readLine(in);
        if (!line) {
            return std::nullopt;
        }
        int cents = 0;
        if (parsePriceToCents(*line, cents)) {
            return cents;
        }
        std::cout << "Ошибка! Цена должна быть положительным числом, например 2.45.\n";
    }
}

std::optional<int> readMenuChoice(int min, int max,
                                  std::istream& in,
                                  const std::string& prompt) {
    for (;;) {
        std::cout << prompt;
        const auto line = readLine(in);
        if (!line) {
            return std::nullopt;
        }
        int choice = 0;
        std::istringstream stream(*line);
        if (stream >> choice) {
            std::string tail;
            // Успешное чтение tail означает лишние символы после числа.
            if (!(stream >> tail) && choice >= min && choice <= max) {
                return choice;
            }
        }
        std::cout << "Некорректный ввод, попробуйте снова.\n";
    }
}
