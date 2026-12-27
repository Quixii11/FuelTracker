#pragma once

#include <iostream>
#include <istream>
#include <optional>
#include <string>

// Проверка даты в формате ДД.ММ.ГГГГ с учётом дней в месяце и високосных лет.
bool isValidDate(const std::string& date);

// Проверка даты в формате YYYY-MM-DD (внутренний формат базы данных).
bool isValidIsoDate(const std::string& date);

// Преобразование ДД.ММ.ГГГГ -> YYYY-MM-DD (вызывать только для корректной даты).
std::string dateToIso(const std::string& date);

// Преобразование YYYY-MM-DD -> ДД.ММ.ГГГГ для отображения.
std::string dateToDisplay(const std::string& isoDate);

// Разбор цены в рублях ("2.45" или "2,45") в копейки (245).
bool parsePriceToCents(const std::string& text, int& cents);

// Все функции ввода возвращают std::nullopt при конце ввода (EOF),
// чтобы меню могло завершиться корректно без бесконечного цикла.
std::optional<std::string> readLine(std::istream& in = std::cin);
std::optional<std::string> readDate(std::istream& in = std::cin);
std::optional<std::string> readFuelType(std::istream& in = std::cin);
std::optional<double> readPositiveAmount(std::istream& in = std::cin);
std::optional<int> readPriceInCents(std::istream& in = std::cin);
std::optional<int> readMenuChoice(int min, int max,
                                  std::istream& in = std::cin,
                                  const std::string& prompt = "Выберите действие: ");
