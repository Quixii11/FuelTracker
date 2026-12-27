# Руководство по проекту FuelTracker

Документ объясняет весь проект на русском языке: как он устроен, зачем нужен каждый файл и класс, как работают SQLite и CMake, и какие вопросы могут задать на собеседовании на C++ Trainee / Junior.

---

## 15.1. Общая архитектура

Программа запускается из `src/main.cpp`:

```text
main()
   ↓
Database            (открывает SQLite, создаёт таблицы и индексы)
   ↓
FuelRepository      (операции с покупками)
UserRepository      (операции с пользователями)
   ↓
Menu                (вход, меню администратора/пользователя)
   ↓
Выбор действия
   ↓
Input               (проверка введённых данных)
   ↓
FuelRepository      (подготовленный SQL-запрос)
   ↓
SQLite              (запись или чтение строки таблицы)
   ↓
Результат → консоль
```

Порядок создания объектов в `main()` важен: `Database` живёт дольше всех репозиториев и меню, поэтому ссылки `Database&` внутри `FuelRepository` и `UserRepository`, а также ссылки на репозитории внутри `Menu` остаются действительными до завершения `main()`. При выходе деструкторы вызываются в обратном порядке: сначала `Menu`, затем репозитории, последним `Database`, который закрывает соединение.

Объект `Database` не является глобальным: путь к базе передаётся в конструктор, поэтому тесты создают собственную временную базу и не трогают рабочую `data/fuel_tracker.db`.

### Роли

При первом запуске таблица `users` пуста, и `Menu::createFirstAdmin()` предлагает создать первого администратора. В дальнейшем `Menu::login()` сравнивает логин и пароль через `UserRepository::authenticate()` и выбирает `adminMenu()` (роль 1) или `userMenu()` (роль 0). Права сохранены из исходной курсовой: добавлять покупки, управлять учётными записями и запускать импорт может только администратор; остальные операции доступны обоим.

---

## 15.2. Каждый файл

### Заголовочные файлы (`include/`)

| Файл | Назначение | Основные сущности | Связи |
|---|---|---|---|
| `FuelPurchase.h` | Модель покупки и расчёт стоимости | `struct FuelPurchase`, `calculateCostCents`, `calculateTotalCents`, `formatRubles` | Используется в `FuelRepository`, `Menu`, тестах |
| `Database.h` | Владение соединением SQLite и запросами | `class Statement`, `class Database` | Используется обоими репозиториями |
| `FuelRepository.h` | Интерфейс операций с покупками | `class FuelRepository`, `struct ImportResult` | Принимает `Database&`, используется в `Menu` |
| `User.h` | Модель учётной записи | `struct User` | Используется в `UserRepository`, `Menu` |
| `UserRepository.h` | Интерфейс операций с пользователями | `class UserRepository` | Принимает `Database&`, используется в `Menu` |
| `Input.h` | Консольный ввод и проверки | `isValidDate`, `dateToIso`, `dateToDisplay`, `parsePriceToCents`, `read*` | Используется в `Menu`, `FuelRepository`, тестах |
| `Menu.h` | Интерфейс консольного приложения | `class Menu` | Хранит ссылки на оба репозитория |

### Файлы реализаций (`src/`)

| Файл | Назначение | Основные функции | Входные параметры и возврат | Ключевые конструкции C++ |
|---|---|---|---|---|
| `FuelPurchase.cpp` | Расчёт и форматирование денег | `calculateCostCents(const FuelPurchase&)` → `int` копеек; `calculateTotalCents(const std::vector<FuelPurchase>&)` → `int`; `formatRubles(int)` → `std::string` | `const&` для объектов, `int` для копеек | `std::llround`, `std::ostringstream`, `std::setw`, `std::setfill`, `std::overflow_error` |
| `Database.cpp` | RAII SQLite | `Database::Database(const std::string&)`, `~Database()`, `createSchema()`, методы `Statement` | Путь к файлу БД; SQL-строка; индекс параметра | `std::filesystem::create_directories`, `sqlite3_open_v2`, `sqlite3_prepare_v2`, `sqlite3_finalize`, move-семантика, `noexcept` |
| `FuelRepository.cpp` | SQL-операции и импорт | `add`, `getAll`, `findByDate`, `findByFuelType`, `findByPrice`, `sortByDate`, `sortByAmount`, `calculateTotal`, `findMaxPurchase`, `importLegacyFile` | `const FuelPurchase&`, даты/цены; возвращают `std::vector<FuelPurchase>`, `double`, `std::optional<FuelPurchase>`, `ImportResult` | `Statement` (RAII), `std::optional`, `std::max_element`, лямбда, `std::ifstream`, `std::istringstream` |
| `UserRepository.cpp` | SQL-операции с пользователями | `empty`, `authenticate`, `add`, `getAll` | Логин/пароль; `std::optional<User>`, `std::vector<User>` | `Statement`, `std::optional`, `std::move`, `std::invalid_argument` |
| `Input.cpp` | Ввод и валидация | `isValidDate`, `dateToIso`, `dateToDisplay`, `parsePriceToCents`, `readDate`, `readFuelType`, `readPositiveAmount`, `readPriceInCents`, `readMenuChoice`, `readLine` | `std::istream& in = std::cin`; возвращают `bool`, `std::string`, `std::optional<T>` | `std::optional`, `std::getline`, `std::istringstream`, `std::isdigit`, `std::isfinite`, `std::llround` |
| `Menu.cpp` | Интерфейс и сценарии | `run`, `createFirstAdmin`, `login`, `adminMenu`, `userMenu`, `handlePurchaseAction`, `addPurchase`, `showPurchases`, `findByDate`, `filterByFuelType`, `filterByPrice`, `showTotal`, `showMaxPurchase`, `importLegacyData`, `addUser`, `showUsers` | Пункты меню и данные от `Input`; разделение ССЫЛКИ на репозитории | `switch`, `try/catch`, `std::setw`, `std::left`, функции-члены и статические методы |
| `main.cpp` | Точка входа | `main()` | Нет аргументов | `try/catch (const std::exception&)`, `#ifdef _WIN32`, `SetConsoleCP(CP_UTF8)` |

### Прочие файлы

- `CMakeLists.txt` — описание сборки: библиотека `FuelTracker_core`, исполняемый файл `FuelTracker`, подключение SQLite и тестов.
- `tests/CMakeLists.txt` — регистрация двух тестовых программ в CTest.
- `tests/input_tests.cpp` — тесты даты, чисел, цены и конца ввода; для подавления приглашений используется маленький RAII-класс `SilentOutput`, перенаправляющий `std::cout`.
- `tests/repository_tests.cpp` — тесты всех операций репозитория на временной базе, сохранения, импорта и пользователей.
- `legacy/original_coursework.cpp` — сохранённый исходный листинг курсовой (динамические массивы, `users.txt`, `fuel_data.txt`).
- `data/.gitkeep` — держит папку `data/` в репозитории; файл `data/fuel_tracker.db` создаётся при запуске и исключён через `.gitignore`.

---

## 15.3. Каждый класс и структура

### `FuelPurchase` (struct, Rule of Zero)

Поля: `id` (присваивается SQLite), `date` (ISO `YYYY-MM-DD`), `fuelType`, `amountLiters` (`double`), `priceCents` (`int`). Не содержит указателей и не владеет ресурсами, поэтому не объявляет конструктор, деструктор или операции копирования — компилятор создаёт их корректно автоматически (Rule of Zero). Свободные функции `calculateCostCents`, `calculateTotalCents`, `formatRubles` принимают структуру по `const&`, чтобы не копировать строки.

### `Statement` (RAII-владелец `sqlite3_stmt*`)

Зачем нужен: SQLite требует вызова `sqlite3_finalize()` для каждого подготовленного запроса. Если забыть это сделать или если между `prepare` и `finalize` выбросить исключение, ресурс утечёт.

- Конструктор `Statement(sqlite3* db, const std::string& sql)` вызывает `sqlite3_prepare_v2`. При ошибке бросает `std::runtime_error`.
- Деструктор вызывает `sqlite3_finalize(stmt_)`, если указатель не равен `nullptr`.
- Копирование удалено (`= delete`), иначе два объекта освободили бы один и тот же запрос.
- Перемещение (`Statement(Statement&&) noexcept` и `operator=`) передаёт владение: у источника указатель обнуляется.
- `bindText` использует `SQLITE_TRANSIENT`, поэтому SQLite копирует строку immediately и не зависит от времени жизни `std::string`.
- `step()` возвращает `true`, если получена строка (`SQLITE_ROW`), и `false`, если запрос завершён (`SQLITE_DONE`).

### `Database` (RAII-владелец `sqlite3*`)

Зачем нужен: инкапсулирует открытие, инициализацию схемы и закрытие соединения.

- Конструктор создаёт родительский каталог через `std::filesystem::create_directories`, открывает базу через `sqlite3_open_v2` с флагами `READWRITE | CREATE`, задаёт `sqlite3_busy_timeout(5000)` и вызывает `createSchema()`.
- `createSchema()` выполняет `CREATE TABLE IF NOT EXISTS` для `fuel_purchases` и `users`, а также `CREATE INDEX IF NOT EXISTS` для `idx_purchase_date` и `idx_fuel_type`. `IF NOT EXISTS` гарантирует, что повторный запуск не удалит данные.
- Деструктор вызывает `sqlite3_close(connection_)`.
- Копирование и перемещение удалены: владелец соединения должен быть единственным.
- `handle()` возвращает `sqlite3*` для использования в `Statement`.

### `FuelRepository`

Зачем нужен: единственное место, где находятся SQL-запросы к покупкам. Хранит `Database& db_` (не владеет соединением). Методы, не изменяющие состояние, объявлены `const` — это позволяет вызывать их через константную ссылку и явно документирует намерение не изменять объект.

- `add(const FuelPurchase&)` проверяет данные и выполняет `INSERT` с четырьмя параметрами (`?`).
- `getAll()`, `findByDate`, `findByFuelType`, `findByPrice`, `sortByDate`, `sortByAmount` возвращают `std::vector<FuelPurchase>` через общий вспомогательный метод `readRows(Statement&)`.
- `calculateTotal()` возвращает общую стоимость в рублях как `double`, но суммирует целые копейки (`calculateTotalCents`), чтобы не копить ошибку округления.
- `findMaxPurchase()` возвращает `std::optional<FuelPurchase>`: `std::nullopt` для пустой таблицы, иначе покупку с максимальным `calculateCostCents` (найденную через `std::max_element`).
- `importLegacyFile` читает старый файл построчно, проверяет дату и числа, преобразует форматы и перед вставкой вызывает `hasSamePurchase`, чтобы повторный импорт не создавал дубликаты.

### `User` (struct) и `UserRepository`

`User` повторяет структуру из исходной курсовой, дополненную `id` из базы. `UserRepository` хранит `Database& db_`, проверяет логин/пароль подготовленным запросом `SELECT ... WHERE login = ? AND password = ?`, добавляет записи и возвращает список пользователей. `std::optional<User>` позволяет выразить отсутствие совпадения без sentinel-значений вроде пустого логина.

### `Menu`

Зачем нужен: отделяет консольный диалог от SQL. Хранит ссылки `FuelRepository& fuelRepository_` и `UserRepository& userRepository_`, а также путь к файлу для импорта. Все обращения к репозиториям обёрнуты в `try/catch`, поэтому ошибка БД выводится понятным сообщением, а не завершает программу. `handlePurchaseAction(int choice)` общий для обоих меню: пользовательское меню сдвигает номера пунктов на +1, т. к. у пользователя нет пункта «Добавить покупку».

---

## 15.4. SQLite

### Схема базы

```sql
CREATE TABLE IF NOT EXISTS fuel_purchases (
    id INTEGER PRIMARY KEY,
    purchase_date TEXT NOT NULL,
    fuel_type TEXT NOT NULL,
    amount_liters REAL NOT NULL CHECK (amount_liters > 0),
    price_cents INTEGER NOT NULL CHECK (price_cents > 0)
);

CREATE INDEX IF NOT EXISTS idx_purchase_date ON fuel_purchases(purchase_date);
CREATE INDEX IF NOT EXISTS idx_fuel_type ON fuel_purchases(fuel_type);

CREATE TABLE IF NOT EXISTS users (
    id INTEGER PRIMARY KEY,
    login TEXT NOT NULL UNIQUE,
    password TEXT NOT NULL,
    role INTEGER NOT NULL CHECK (role IN (0, 1))
);
```

`INTEGER PRIMARY KEY` в SQLite — псевдоним `rowid`: значение присваивается автоматически, если не указано при `INSERT`. `CHECK` перекладывает проверку положительности на базу, `UNIQUE` не позволяет создать два одинаковых логина. Индексы ускоряют поиск и сортировку по дате и фильтрацию по марке топлива.

### Полный путь добавления покупки

```text
Пользователь вводит: 25.12.2026 / АИ-95 / 40 / 2.45
       ↓
Input: isValidDate() проверяет дату, dateToIso() даёт "2026-12-25",
       readPositiveAmount() даёт 40.0, readPriceInCents() даёт 245
       ↓
Menu::addPurchase() собирает FuelPurchase
       ↓
FuelRepository::add(purchase) проверяет поля и готовит INSERT с 4 параметрами
       ↓
Statement::bindText / bindDouble / bindInt связывают значения с '?'
       ↓
Statement::step() выполняет INSERT
       ↓
SQLite записывает строку в data/fuel_tracker.db (сохранение между запусками)
```

### Разбор основных запросов

- `INSERT INTO fuel_purchases (purchase_date, fuel_type, amount_liters, price_cents) VALUES (?, ?, ?, ?);` — `?` и `sqlite3_bind_*` передают значения отдельно от текста SQL, что исключает SQL-инъекции и ошибки экранирования.
- `SELECT ... FROM fuel_purchases WHERE purchase_date = ? ORDER BY id;` — поиск по ISO-дате; `ORDER BY id` даёт стабильный порядок.
- `SELECT ... WHERE fuel_type = ?;` — фильтрация по марке (использует `idx_fuel_type`).
- `SELECT ... WHERE price_cents BETWEEN ? AND ?;` — обе границы включаются; при `min > max` запрос не выполняется (проверка в `findByPrice` и в `Menu::filterByPrice`).
- `SELECT ... ORDER BY purchase_date ASC, id ASC;` и `ORDER BY amount_liters ASC, id ASC;` — сортировка средствами SQL, дополнительной сортировки в C++ нет.

---

## 15.5. CMake

Корневой `CMakeLists.txt`:

- `cmake_minimum_required(VERSION 3.16)` — минимальная версия CMake, поддерживающая `find_package(SQLite3)` и импортированную цель SQLite.
- `project(FuelTracker LANGUAGES CXX)` — имя проекта и язык C++.
- `set(CMAKE_CXX_STANDARD 17)` и `CMAKE_CXX_STANDARD_REQUIRED ON` — требуется именно C++17 (нужны `std::optional` и `std::filesystem`).
- `find_package(SQLite3 REQUIRED)` — ищет заголовок `sqlite3.h` и библиотеку; `REQUIRED` даёт понятную ошибку при отсутствии зависимости. Перед вызовом `CMakeLists.txt` подсказывает CMake папку `<mingw_root>/opt` (так SQLite лежит в поставке MinGW вместе с Qt), а также пробрасывает ручные переменные `SQLITE3_INCLUDE_DIR` / `SQLITE3_LIBRARY` для совместимости с CMake 3.x и 4.x.
- `add_library(FuelTracker_core STATIC ...)` — собирает все модули, кроме `main.cpp`, в статическую библиотеку. Одна и та же реализация подключается и к приложению, и к тестам, поэтому тесты проверяют реальный код.
- `target_include_directories(FuelTracker_core PUBLIC include)` — `PUBLIC` означает, что папка `include/` автоматически добавляется и при сборке самой библиотеки, и при сборке всех целей, которые линкуются с ней.
- `target_link_libraries(FuelTracker_core PUBLIC SQLite3::SQLite3)` — подключает SQLite и передаёт зависимость дальше приложению и тестам; для CMake < 4.3 добавляется алиас `SQLite3::SQLite3` → `SQLite::SQLite3`.
- `include(CTest)` и `add_subdirectory(tests)` — подключают тестирование; `add_test` регистрирует тесты для `ctest`.

Если бы `add_library()` не использовался, он работал бы так: `add_library(math_utils STATIC src/math_utils.cpp)` создаёт статическую библиотеку из указанных исходников; затем `target_link_libraries(FuelTracker PRIVATE math_utils)` подключает её к исполняемому файлу.

Флаги компилятора: для MSVC задаётся `/utf-8` (иначе русские строковые литералы в исходниках UTF-8 будут интерпретироваться в системной кодировке), для GCC/Clang — `-Wall -Wextra -Wpedantic`.

---

## 15.6. Подготовка к собеседованию

1. **Почему выбран `std::vector`?** Он заменяет ручные `new[]`/`delete[]`, сам управляет памятью, хранит элементы непрерывно, имеет `.size()`, освобождает память в деструкторе даже при исключении.
2. **Что такое RAII?** Привязка времени жизни ресурса к времени жизни объекта: ресурс захватывается в конструкторе и освобождается в деструкторе. Примеры: `Database` (`sqlite3*`), `Statement` (`sqlite3_stmt*`).
3. **Почему `Database` запрещает копирование?** Иначе два объекта владели бы одним `sqlite3*`, и первый же деструктор закрыл бы соединение для второго (двойное закрытие и use-after-free).
4. **Где используется `const`?** Методы чтения репозиториев, `const FuelPurchase&` и `const std::string&` для параметров без копирования, `const auto` для локальных результатов, `const std::exception&` в `catch`.
5. **Чем компиляция отличается от линковки?** Компиляция превращает каждый `.cpp` в объектный файл; линковка собирает объектные файлы и библиотеки в исполняемый файл, разрешая ссылки между модулями.
6. **Как работает SQLite?** Встраиваемая библиотека без отдельного сервера: база — один файл, запросы выполняются через C API (`sqlite3_open_v2`, `sqlite3_prepare_v2`, `sqlite3_bind_*`, `sqlite3_step`, `sqlite3_finalize`, `sqlite3_close`).
7. **Что делает `PRIMARY KEY`?** Уникально идентифицирует строку и создаёт индекс; `INTEGER PRIMARY KEY` в SQLite связан с `rowid` и автоинкрементируется.
8. **Как работает `ORDER BY`?** Сортирует результат запроса по указанным столбцам; `ASC` — по возрастанию. Для ISO-даты порядок строк совпадает с хронологическим.
9. **Почему дата хранится в ISO-формате?** `YYYY-MM-DD` лексикографически сортируется и сравнивается так же, как по календарю; это упрощает SQL-запросы и индекс.
10. **Что такое репозиторий?** Класс-прослойка, инкапсулирующая доступ к хранилищу данных; остальная программа работает с его методами, а не с SQL.
11. **Как приложение обрабатывает ошибки ввода?** Функции из `Input.cpp` повторяют запрос при неверных данных, сбрасывают ошибочное состояние потока чтением строки; при EOF возвращают `std::nullopt`, и меню корректно выходит.
12. **Как подключается SQLite в CMake?** `find_package(SQLite3 REQUIRED)` находит библиотеку и создаёт импортированную цель `SQLite3::SQLite3` (в CMake < 4.3 называлась `SQLite::SQLite3`), которую передают в `target_link_libraries`.
13. **Чем `vector` отличается от динамического массива?** Управляет памятью и размером автоматически, знает `.size()`, может расти (`push_back`), очищает память в деструкторе; ручные `new[]`/`delete[]` требуют счётчиков и обычно приводят к утечкам при исключениях.
14. **Какая сложность у `std::sort`?** O(N log N) в среднем и худшем случае (в C++11 и позже — introsort). В этом проекте сортировка выполняется SQL через `ORDER BY`, поэтому `std::sort` не используется.
15. **Когда используется `std::optional`?** Когда результат может отсутствовать: `findMaxPurchase()` на пустой таблице, `authenticate()` при неверном пароле, функции ввода при EOF.
16. **Зачем разделены меню и репозиторий?** Разделение ответственности: консольный диалог не зависит от SQL, а репозиторий можно протестировать отдельно с временной базой.
17. **Почему цена хранится в копейках?** Денежные значения представляются целыми числами, что исключает накопление ошибок двоичной плавающей точки при сложении.
18. **Что такое подготовленный запрос?** SQL-текст компилируется один раз с параметрами `?`, затем в них подставляются значения через `sqlite3_bind_*`. Это безопаснее конкатенации строк и быстрее при повторении.
19. **Что делает `CHECK` в таблице?** Ограничивает допустимые значения на уровне БД: `amount_liters > 0`, `price_cents > 0`, `role IN (0, 1)`.
20. **Что такое индекс и зачем он нужен?** Дополнительная структура (B-дерево), ускоряющая поиск, фильтрацию и сортировку по индексируемому столбцу ценой более медленной записи и дополнительного места на диске.
21. **Почему в `Statement` объявлен `noexcept` у перемещения?** Операции перемещения не выделяют память и не могут выбросить исключение; `noexcept` позволяет контейнерам выбирать более быстрый путь при перемещении.
22. **Что такое `std::filesystem::create_directories`?** Создаёт каталог вместе с недостающими родительскими; используется для автоматического создания папки `data/`.
23. **Как обеспечивается сохранение между запусками?** Данные хранятся в файле SQLite; `INSERT` сразу фиксирует строку, а при следующем запуске `Database` открывает тот же файл без очистки.
24. **Что происходит при EOF во время ввода?** `std::getline` возвращает false, функция ввода возвращает `std::nullopt`, меню печатает сообщение о выходе и завершает работу без бесконечного цикла.
25. **Как работает импорт без дубликатов?** Каждая корректная строка старого файла преобразуется в `FuelPurchase`, и перед `INSERT` выполняется `SELECT 1 ... LIMIT 1` с теми же четырьмя полями; если запись уже есть, строка считается дубликатом и пропускается.

---

## 19. Маршрут изучения кода автором

| Шаг | Что читать | Что понять | Ключевые конструкции C++ |
|---|---|---|---|
| 1 | `include/FuelPurchase.h`, `src/FuelPurchase.cpp` | Структуры, типы данных, расчёт стоимости в копейках | `struct`, `const&`, `std::llround`, `std::ostringstream`, `std::setw` |
| 2 | `src/main.cpp` | Порядок жизни объектов, обработка исключений | `try/catch`, `std::exception`, `#ifdef _WIN32`, RAII-порядок деструкторов |
| 3 | `include/Input.h`, `src/Input.cpp` | Проверка даты, числа, цены, повторный ввод, EOF | `std::optional`, `std::getline`, `std::istringstream`, `std::isdigit`, `std::isfinite` |
| 4 | `include/Menu.h`, `src/Menu.cpp` | Авторизация, меню ролей, сценарии, табличный вывод | Ссылки-члены, `switch`, `try/catch`, `std::left`, `std::setw` |
| 5 | `include/Database.h` | Интерфейс `Database` и RAII-класса `Statement` | `= delete`, move-конструктор, `noexcept`, `sqlite3*` |
| 6 | `src/Database.cpp` | Открытие базы, схема, освобождение ресурсов | `std::filesystem`, `sqlite3_open_v2`, `sqlite3_prepare_v2`, `sqlite3_finalize`, raw string literal `R"(...)"` |
| 7 | `include/FuelRepository.h`, `include/UserRepository.h` | Методы классов, контракты, `std::optional` | `const`-методы, `std::vector`, `std::optional`, вложенная структура `ImportResult` |
| 8 | `src/FuelRepository.cpp`, `src/UserRepository.cpp` | Подготовленные запросы, импорт, статистика | `Statement`, `sqlite3_bind_*`, `std::max_element`, лямбда, `std::ifstream` |
| 9 | `CMakeLists.txt`, `tests/CMakeLists.txt` | Компиляция, линковка, подключение SQLite и CTest | `add_library`, `add_executable`, `target_link_libraries`, `find_package`, `add_test` |
| 10 | `tests/input_tests.cpp`, `tests/repository_tests.cpp` | Проверка поведения на граничных случаях | `std::istringstream`, `std::filesystem::temp_directory_path`, RAII для перенаправления `std::cout` |

Рекомендуемый порядок чтения исходной курсовой и сравнения: `legacy/original_coursework.cpp` → `include/FuelPurchase.h` → `src/FuelRepository.cpp`. Обратите внимание, как `User*`/`FuelPurchase*`, `userCount`/`recordCount`, `userCapacity`/`recordCapacity`, `loadFromFile()` и `saveToFile()` заменены на `std::vector`, `Database` и `FuelRepository`.
