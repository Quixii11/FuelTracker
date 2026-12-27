#include "Input.h"

#include <iostream>
#include <sstream>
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

// Подавляет приглашения меню ввода во время тестов.
class SilentOutput {
public:
    SilentOutput() : old_(std::cout.rdbuf(null_.rdbuf())) {}
    ~SilentOutput() { std::cout.rdbuf(old_); }

private:
    std::ostringstream null_;
    std::streambuf* old_;
};

} // namespace

int main() {
    CHECK(isValidDate("25.12.2026"));
    CHECK(isValidDate("29.02.2024"));  // Високосный год
    CHECK(!isValidDate("29.02.2025"));
    CHECK(!isValidDate("31.02.2026"));
    CHECK(!isValidDate("99.12.2026"));
    CHECK(!isValidDate("ab.cd.efgh"));
    CHECK(!isValidDate("25.12.26"));
    CHECK(!isValidDate("31.04.2026"));
    CHECK(isValidDate("30.04.2026"));
    CHECK(isValidDate("29.02.2000"));
    CHECK(!isValidDate("29.02.1900"));

    CHECK(isValidIsoDate("2026-12-25"));
    CHECK(isValidIsoDate("2024-02-29"));
    CHECK(!isValidIsoDate("2025-02-29"));
    CHECK(!isValidIsoDate("25.12.2026"));

    CHECK(dateToIso("25.12.2026") == "2026-12-25");
    CHECK(dateToDisplay("2026-12-25") == "25.12.2026");

    int cents = 0;
    CHECK(parsePriceToCents("2.45", cents) && cents == 245);
    CHECK(parsePriceToCents("2,45", cents) && cents == 245);
    CHECK(!parsePriceToCents("-1.00", cents));
    CHECK(!parsePriceToCents("0", cents));
    CHECK(!parsePriceToCents("hello", cents));
    CHECK(!parsePriceToCents("2.45abc", cents));

    {
        SilentOutput silent;
        std::istringstream in("31.02.2026\n25.12.2026\n");
        const auto date = readDate(in);
        CHECK(date && *date == "2026-12-25");

        std::istringstream eofIn("");
        CHECK(!readDate(eofIn));
    }

    {
        SilentOutput silent;
        std::istringstream in("hello\n-10\n0\n40.5\n");
        const auto amount = readPositiveAmount(in);
        CHECK(amount && *amount == 40.5);

        std::istringstream eofIn("0");
        CHECK(!readPositiveAmount(eofIn));
    }

    {
        SilentOutput silent;
        std::istringstream in("abc\n-2.30\n2,45\n");
        const auto price = readPriceInCents(in);
        CHECK(price && *price == 245);

        std::istringstream eofIn("");
        CHECK(!readPriceInCents(eofIn));
    }

    {
        SilentOutput silent;
        std::istringstream in("hello\n99\n2\n");
        const auto choice = readMenuChoice(0, 12, in);
        CHECK(choice && *choice == 2);

        std::istringstream eofIn("");
        CHECK(!readMenuChoice(0, 12, eofIn));
    }

    {
        SilentOutput silent;
        std::istringstream in("  АИ-95  \n");
        const auto fuelType = readFuelType(in);
        CHECK(fuelType && *fuelType == "АИ-95");
    }

    if (failures == 0) {
        std::cout << "input_tests: all passed\n";
    }
    return failures == 0 ? 0 : 1;
}
