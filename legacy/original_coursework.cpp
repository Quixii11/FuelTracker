Приложение А:
#include <iostream>
#include <fstream>
#include <string>
#include <iomanip>
#include <windows.h>

using namespace std;

struct User {
    string login;
    string password;
    int role; // 0 = user, 1 = admin
};

struct FuelPurchase {
    string date;
    string fuelType;
    double amount;
    double price;
};

User* users = nullptr;
int userCount = 0;
int userCapacity = 2;

FuelPurchase* records = nullptr;
int recordCount = 0;
int recordCapacity = 2;

// Проверка корректности даты
bool isValidDate(const string& date) {
    if (date.length() != 10 || date[2] != '.' || date[5] != '.') {
        return false;
    }
    int day = stoi(date.substr(0, 2));
    int month = stoi(date.substr(3, 2));
    int year = stoi(date.substr(6, 4));
    if (year < 1000 || year > 9999) return false;
    if (month < 1 || month > 12) return false;
    if (day < 1 || day > 31) return false;
    if ((month == 4 || month == 6 || month == 9 || month == 11) && day > 30) {
        return false;
    }
    if (month == 2) {
        bool isLeap = (year % 400 == 0) || (year % 100 != 0 && year % 4 == 0);
        if (day > (isLeap ? 29 : 28)) {
            return false;
        }
    }
    return true;
}

// Преобразование даты в число (ДД.ММ.ГГГГ -> ГГГГММДД)
long dateToNumber(const string& date) {
    int day = stoi(date.substr(0, 2));
    int month = stoi(date.substr(3, 2));
    int year = stoi(date.substr(6, 4));
    return year * 10000 + month * 100 + day;
}

// Загрузка пользователей из файла
void loadUsers() {
    ifstream file("users.txt");
    if (!file) {
        // Создаем файл с учетными данными администратора
        ofstream outFile("users.txt");
        outFile << "admin\n1234\n1\n";
        outFile.close();
        // Добавим admin в массив пользователей
        users[0].login = "admin";
        users[0].password = "1234";
        users[0].role = 1;
        userCount = 1;
        return;
    }

    userCount = 0;
    User user;
    while (file >> user.login >> user.password >> user.role) {
        if (userCount >= userCapacity) {
            userCapacity *= 2;
            User* newUsers = new User[userCapacity];
            for (int i = 0; i < userCount; i++) {
                newUsers[i] = users[i];
            }
            delete[] users;
            users = newUsers;
        }
        users[userCount++] = user;
    }
    file.close();
}

// Загрузка данных о покупках из файла
void loadFromFile() {
    ifstream file("fuel_data.txt");
    if (!file) {
        // Сообщение об отсутствии файла
        return;
    }
    // Очистим текущие записи
    recordCount = 0;
    FuelPurchase record;
    while (file >> record.date >> record.fuelType >> record.amount >> record.price) {
        if (recordCount >= recordCapacity) {
            recordCapacity *= 2;
            FuelPurchase* newRecords = new FuelPurchase[recordCapacity];
            for (int i = 0; i < recordCount; i++) {
                newRecords[i] = records[i];
            }
            delete[] records;
            records = newRecords;
        }
        records[recordCount++] = record;
    }
    file.close();
}
// Авторизация
int login() {
    string username, password;
    cout << "Введите логин: ";
    cin >> username;
    cout << "Введите пароль: ";
    cin >> password;
    for (int i = 0; i < userCount; i++) {
        if (users[i].login == username && users[i].password == password) {
            cout << "Вход выполнен успешно!\n";
            return users[i].role;
        }
    }
    cout << "Неверный логин или пароль.\n";
    return -1;
}

// Добавление новой учетной записи
void addUser() {
    if (userCount >= userCapacity) {
        userCapacity *= 2;
        User* newUsers = new User[userCapacity];
        for (int i = 0; i < userCount; i++) {
            newUsers[i] = users[i];
        }
        delete[] users;
        users = newUsers;
    }
    User newUser;
    cout << "Введите логин: ";
    cin >> newUser.login;
    cout << "Введите пароль: ";
    cin >> newUser.password;
    newUser.role = 0;
    users[userCount++] = newUser;
    ofstream file("users.txt", ios::app);
    file << newUser.login << "\n" << newUser.password << "\n" << newUser.role << "\n";
    file.close();
    cout << "Учетная запись успешно добавлена!\n";
}

// Добавление записи о покупке топлива
void addRecord() {
    if (recordCount >= recordCapacity) {
        recordCapacity *= 2;
        FuelPurchase* newRecords = new FuelPurchase[recordCapacity];
        for (int i = 0; i < recordCount; i++) {
            newRecords[i] = records[i];
        }
        delete[] records;
        records = newRecords;
    }
    FuelPurchase newRecord;
    do {
        cout << "Введите дату (ДД.ММ.ГГГГ): ";
        cin >> newRecord.date;
        if (!isValidDate(newRecord.date)) {
            cout << "Ошибка! Дата должна быть в формате ДД.ММ.ГГГГ и быть корректной.\n";
        }
    } while (!isValidDate(newRecord.date));
    cout << "Введите тип бензина: ";
    cin >> newRecord.fuelType;
    do {
        cout << "Введите количество литров: ";
        cin >> newRecord.amount;
        if (newRecord.amount <= 0) {
            cout << "Количество должно быть положительным числом!\n";
        }
    } while (newRecord.amount <= 0);
    do {
        cout << "Введите цену за литр: ";
        cin >> newRecord.price;
        if (newRecord.price <= 0) {
            cout << "Цена должна быть положительным числом!\n";
        }
    } while (newRecord.price <= 0);
    records[recordCount++] = newRecord;
    cout << "Запись успешно добавлена!\n";
}

// Отображение всех записей о покупке топлива
void displayRecords() {
    // Если в памяти нет записей, попробуем прочитать их из файла
    if (recordCount == 0) {
        loadFromFile();
    }

    if (recordCount == 0) {
        cout << "Записи отсутствуют.\n";
        return;
    }
    cout << "Список всех записей:\n";
    for (int i = 0; i < recordCount; i++) {
        cout << i + 1 << ". Дата: " << records[i].date
            << ", Тип: " << records[i].fuelType
            << ", Кол-во: " << records[i].amount
            << " л, Цена: " << records[i].price << " руб.\n";
    }
}

// Поиск записи по дате

void searchRecord() {
    string searchDate;
    do {
        cout << "Введите дату для поиска (ДД.ММ.ГГГГ): ";
        cin >> searchDate;
        if (!isValidDate(searchDate)) {
            cout << "Ошибка! Дата должна быть в формате ДД.ММ.ГГГГ и быть корректной.\n";
        }
    } while (!isValidDate(searchDate));
    long searchNum = dateToNumber(searchDate);
    bool found = false;
    for (int i = 0; i < recordCount; i++) {
        long recordNum = dateToNumber(records[i].date);
        if (recordNum == searchNum) {
            cout << "Найдено: Дата: " << records[i].date
                 << ", Тип: " << records[i].fuelType
                 << ", Кол-во: " << records[i].amount
                 << " л, Цена: " << records[i].price << " руб.\n";
            found = true;
        }
    }
    if (!found) {
        cout << "Записи на указанную дату не найдены.\n";
    }
}

// Сортировка записей по дате
void sortRecords() {
    for (int i = 0; i < recordCount - 1; i++) {
        for (int j = 0; j < recordCount - i - 1; j++) {
            long date1 = dateToNumber(records[j].date);
            long date2 = dateToNumber(records[j + 1].date);
            if (date1 > date2) {
                swap(records[j], records[j + 1]);
            }
        }
    }
    cout << "Записи отсортированы по дате.\n";
}


// Сортировка по количеству
void sortByAmount() {
    for (int i = 0; i < recordCount - 1; i++) {
        for (int j = 0; j < recordCount - i - 1; j++) {
            if (records[j].amount > records[j + 1].amount) {
                swap(records[j], records[j + 1]);
            }
        }
    }
    cout << "Записи отсортированы по количеству литров.\n";
}
// Фильтрация по марке бензина
void filterByFuelType() {
    string type;
    cout << "Введите марку бензина для фильтрации: ";
    cin >> type;
    bool found = false;
    for (int i = 0; i < recordCount; i++) {
        if (records[i].fuelType == type) {
            cout << "Дата: " << records[i].date
                 << ", Тип: " << records[i].fuelType
                 << ", Кол-во: " << records[i].amount
                 << " л, Цена: " << records[i].price << " руб.\n";
            found = true;
        }
    }
    if (!found) {
        cout << "Записи с маркой '" << type << "' не найдены.\n";
    }
}
// Фильтрация по цене (от - до)
void filterByPrice() {
    double minPrice, maxPrice;
    cout << "Введите минимальную цену: ";
    cin >> minPrice;
    cout << "Введите максимальную цену: ";
    cin >> maxPrice;
    bool found = false;
    for (int i = 0; i < recordCount; i++) {
        if (records[i].price >= minPrice && records[i].price <= maxPrice) {
            cout << "Дата: " << records[i].date
                 << ", Тип: " << records[i].fuelType
                 << ", Цена: " << records[i].price << " руб.\n";
            found = true;
        }
    }
    if (!found) {
        cout << "Записи в указанном диапазоне цен не найдены.\n";
    }
}
// Сохранение в файл
void saveToFile() {
    ofstream file("fuel_data.txt");
    if (!file) {
        cout << "Ошибка сохранения данных!\n";
        return;
    }
    for (int i = 0; i < recordCount; i++) {
        file << records[i].date << " "
             << records[i].fuelType << " "
             << records[i].amount << " "
             << records[i].price << "\n";
    }
    file.close();
    cout << "Данные успешно сохранены в файл.\n";
}
// Подсчет общей суммы продаж
void calculateTotalSales() {
    double total = 0.0;
    for (int i = 0; i < recordCount; i++) {
        total += records[i].amount * records[i].price;
    }
    cout << "Общая сумма продаж: " << fixed << setprecision(2) << total << " руб.\n";
}
// Поиск записи с максимальной покупкой
void findMaxPurchase() {
    if (recordCount == 0) {
        cout << "Нет записей для анализа.\n";
        return;
    }
    int maxIndex = 0;
    double maxValue = records[0].amount * records[0].price;
    for (int i = 1; i < recordCount; i++) {
        double currentValue = records[i].amount * records[i].price;
        if (currentValue > maxValue) {
            maxValue = currentValue;
            maxIndex = i;
        }
    }
    cout << "Максимальная покупка:\n"
         << "Дата: " << records[maxIndex].date
         << ", Тип: " << records[maxIndex].fuelType
         << ", Кол-во: " << records[maxIndex].amount
         << " л, Цена: " << records[maxIndex].price << " руб.\n"
         << "Общая стоимость: " << fixed << setprecision(2) << maxValue << " руб.\n";
}
// Просмотр всех пользователей
void displayUsers() {
    if (userCount == 0) {
        cout << "Нет учетных записей.\n";
        return;
    }
    cout << "Список учетных записей:\n";
    for (int i = 0; i < userCount; i++) {
        cout << "Логин: " << users[i].login << ", Роль: " << (users[i].role == 1 ? "Администратор" : "Пользователь") << endl;
    }
}
// Меню администратора
void adminMenu() {
    int choice;
    do {
        cout << "\nМеню администратора:\n"
             << "1 - Добавить учетную запись\n"
             << "2 - Показать все учетные записи\n"
             << "3 - Добавить запись о покупке\n"
             << "4 - Показать все записи\n"
             << "5 - Найти запись по дате\n"
             << "6 - Сортировать записи по дате\n"
             << "7 - Сортировать по количеству\n"
             << "8 - Фильтровать по марке бензина\n"
             << "9 - Фильтровать по цене\n"
             << "10 - Общая сумма продаж\n"
             << "11 - Максимальная покупка\n"
             << "12 - Сохранить в файл\n"
             << "0 - Выход\n"
             << "Выберите действие: ";
        cin >> choice;
        switch (choice) {
            case 1: addUser(); break;
            case 2: displayUsers(); break;
            case 3: addRecord(); break;
            case 4: displayRecords(); break;
            case 5: searchRecord(); break;
            case 6: sortRecords(); break;
            case 7: sortByAmount(); break;
            case 8: filterByFuelType(); break;
            case 9: filterByPrice(); break;
            case 10: calculateTotalSales(); break;
            case 11: findMaxPurchase(); break;
            case 12: saveToFile(); break;
            case 0: cout << "Выход из меню администратора.\n"; break;
            default: cout << "Некорректный ввод, попробуйте снова.\n";
        }
    } while (choice != 0);
}
// Меню пользователя
void userMenu() {
    int choice;
    do {
        cout << "\nМеню пользователя:\n"
             << "1 - Показать все записи\n"
             << "2 - Поиск записи\n"
             << "3 - Сортировать записи по дате\n"
             << "4 - Сортировать по количеству\n"
             << "5 - Фильтровать по марке бензина\n"
             << "6 - Фильтровать по цене\n"
             << "7 - Общая сумма продаж\n"
             << "8 - Максимальная покупка\n"
             << "0 - Выход\n"
             << "Выберите действие: ";
        cin >> choice;
        switch (choice) {
            case 1: displayRecords(); break;
            case 2: searchRecord(); break;
            case 3: sortRecords(); break;
            case 4: sortByAmount(); break;
        case 5: filterByFuelType(); break;
            case 6: filterByPrice(); break;
            case 7: calculateTotalSales(); break;
            case 8: findMaxPurchase(); break;
            case 0: cout << "Выход из меню пользователя.\n"; break;
            default: cout << "Некорректный ввод, попробуйте снова.\n";
        }
    } while (choice != 0);
}

int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);

    users = new User[userCapacity];
    records = new FuelPurchase[recordCapacity];

    loadUsers();
    loadFromFile(); // <-- ЗАГРУЗКА ДАННЫХ О ПОКУПКАХ ПРИ СТАРТЕ

    if (userCount == 0) {
        cout << "Создана учетная запись администратора: admin / 1234\n";
        loadUsers();
    }

    int role = login();
    if (role == -1) {
        delete[] users;
        delete[] records;
        system("pause");
        return 1;
    }

    if (role == 1) {
        adminMenu();
    } else {
        userMenu();
    }

    delete[] users;
    delete[] records;

    system("pause");
    return 0;
}

