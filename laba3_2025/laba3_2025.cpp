// airport_strategy_unicode.cpp
#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <iomanip>
#include <limits>
#include <stdexcept>
#include <cwctype>   // iswspace
#include <cstdlib>   // wcstol, wcstod
#include <cmath>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

using namespace std;

// -------------------- Console setup --------------------
void setupConsoleUnicode() {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_WTEXT);
    _setmode(_fileno(stdin), _O_WTEXT);
#endif
}

// -------------------- Exceptions --------------------
class InputException : public runtime_error {
public:
    explicit InputException(const wstring& msg) : runtime_error(string("InputException")), message(msg) {}
    wstring message;
};

// -------------------- Utility input functions (wstring) --------------------
wstring trim_ws(const wstring& s) {
    size_t i = 0;
    while (i < s.size() && iswspace(s[i])) ++i;
    if (i == s.size()) return L"";
    size_t j = s.size() - 1;
    while (j > i && iswspace(s[j])) --j;
    return s.substr(i, j - i + 1);
}

// Функция для проверки количества знаков после запятой
bool hasMoreThanTwoDecimals(const wstring& str) {
    size_t dotPos = str.find(L'.');
    if (dotPos == wstring::npos) {
        return false; // Нет точки - нет десятичной части
    }

    // Подсчитываем цифры после точки
    size_t decimalDigits = 0;
    for (size_t i = dotPos + 1; i < str.size(); ++i) {
        if (iswdigit(str[i])) {
            decimalDigits++;
            if (decimalDigits > 2) {
                return true;
            }
        }
    }
    return false;
}

// Функция для округления до 2 знаков после запятой
double roundToTwoDecimals(double value) {
    return round(value * 100.0) / 100.0;
}

wstring readWString(const wstring& prompt) {
    while (true) {
        wcout << prompt;
        wstring line;
        getline(wcin, line);
        wstring t = trim_ws(line);
        if (t.empty()) {
            wcout << L"Ошибка: ввод не может быть пустым или состоять только из пробелов.\n";
            continue;
        }
        return t;
    }
}

long readInt(const wstring& prompt, long min, long max) {
    while (true) {
        wcout << prompt;
        wstring line;
        getline(wcin, line);
        wstring t = trim_ws(line);
        if (t.empty()) {
            wcout << L"Ошибка: введена пустая строка.\n";
            continue;
        }
        wchar_t* endptr = nullptr;
        errno = 0;
        long val = wcstol(t.c_str(), &endptr, 10);
        if (endptr == t.c_str() || *endptr != L'\0' || errno == ERANGE) {
            wcout << L"Некорректные данные (ожидалось целое число).\n";
            continue;
        }
        if (val < min || val > max) {
            wcout << L"Число вне допустимого диапазона (" << min << L"–" << max << L").\n";
            continue;
        }
        return val;
    }
}

double readDouble(const wstring& prompt, double min, double max) {
    while (true) {
        wcout << prompt;
        wstring line;
        getline(wcin, line);
        wstring t = trim_ws(line);
        if (t.empty()) {
            wcout << L"Ошибка: ввод не может быть пустым.\n";
            continue;
        }

        // Проверка на слишком много знаков после запятой
        if (hasMoreThanTwoDecimals(t)) {
            wcout << L"Ошибка: допускается не более 2 знаков после запятой.\n";
            continue;
        }

        wchar_t* endptr = nullptr;
        errno = 0;
        double val = wcstod(t.c_str(), &endptr);
        if (endptr == t.c_str() || *endptr != L'\0' || errno == ERANGE) {
            wcout << L"Некорректные данные (ожидалось число).\n";
            continue;
        }
        if (!(val >= min && val <= max)) {
            wcout << L"Число вне допустимого диапазона (" << min << L"–" << max << L").\n";
            continue;
        }

        // Округляем до 2 знаков после запятой
        val = roundToTwoDecimals(val);
        return val;
    }
}

// -------------------- Strategy Pattern: Pricing Strategies --------------------
// Интерфейс стратегии ценообразования
class PricingStrategy {
public:
    virtual ~PricingStrategy() = default;
    virtual double calculatePrice(double basePrice) const = 0;
    virtual wstring getDescription() const = 0;
    virtual wstring getName() const = 0;
};

// Стратегия без скидки
class NoDiscountStrategy : public PricingStrategy {
public:
    double calculatePrice(double basePrice) const override {
        return basePrice;
    }
    wstring getDescription() const override {
        return L"Без скидки";
    }
    wstring getName() const override {
        return L"Обычный тариф";
    }
};

// Стратегия фиксированной скидки
class FixedDiscountStrategy : public PricingStrategy {
    double discountAmount;
public:
    explicit FixedDiscountStrategy(double discount) : discountAmount(discount) {}

    double calculatePrice(double basePrice) const override {
        double finalPrice = basePrice - discountAmount;
        return finalPrice > 0 ? finalPrice : 0;
    }

    wstring getDescription() const override {
        wchar_t buf[64];
        swprintf(buf, 64, L"Фиксированная скидка: %.2f руб.", discountAmount);
        return wstring(buf);
    }

    wstring getName() const override {
        return L"Тариф со скидкой";
    }
};

// Стратегия процентной скидки
class PercentageDiscountStrategy : public PricingStrategy {
    double discountPercent;
public:
    explicit PercentageDiscountStrategy(double percent) : discountPercent(percent) {}

    double calculatePrice(double basePrice) const override {
        return roundToTwoDecimals(basePrice * (1 - discountPercent / 100.0));
    }

    wstring getDescription() const override {
        wchar_t buf[64];
        swprintf(buf, 64, L"Скидка: %.2f%%", discountPercent);
        return wstring(buf);
    }

    wstring getName() const override {
        return L"Тариф со скидкой %";
    }
};

// -------------------- Domain Model --------------------
// Класс тарифа (направления)
class Tariff {
    wstring destination;
    double basePrice;
    shared_ptr<PricingStrategy> pricingStrategy;

public:
    Tariff(const wstring& dest, double price, shared_ptr<PricingStrategy> strategy)
        : destination(dest), basePrice(price), pricingStrategy(move(strategy)) {}

    const wstring& getDestination() const { return destination; }
    double getBasePrice() const { return basePrice; }
    double getFinalPrice() const { return pricingStrategy->calculatePrice(basePrice); }
    const PricingStrategy& getStrategy() const { return *pricingStrategy; }

    void displayInfo() const {
        wcout << L"Направление: " << destination << L" | ";
        wcout << L"Базовая цена: " << fixed << setprecision(2) << basePrice << L" руб. | ";
        wcout << L"Итоговая цена: " << getFinalPrice() << L" руб. | ";
        wcout << pricingStrategy->getDescription() << L"\n";
    }
};

// Класс аэропорта
class Airport {
    wstring name;
    vector<Tariff> tariffs;

public:
    Airport(const wstring& airportName) : name(airportName) {}

    void addTariff(const Tariff& tariff) {
        tariffs.push_back(tariff);
    }

    // Метод поиска направления с максимальной стоимостью
    const Tariff* findMaxPriceTariff() const {
        if (tariffs.empty()) {
            return nullptr;
        }

        const Tariff* maxTariff = &tariffs[0];
        for (const auto& tariff : tariffs) {
            if (tariff.getFinalPrice() > maxTariff->getFinalPrice()) {
                maxTariff = &tariff;
            }
        }
        return maxTariff;
    }

    // Метод поиска направления с максимальной базовой стоимостью
    const Tariff* findMaxBasePriceTariff() const {
        if (tariffs.empty()) {
            return nullptr;
        }

        const Tariff* maxTariff = &tariffs[0];
        for (const auto& tariff : tariffs) {
            if (tariff.getBasePrice() > maxTariff->getBasePrice()) {
                maxTariff = &tariff;
            }
        }
        return maxTariff;
    }

    void displayAllTariffs() const {
        wcout << L"\n=== ТАРИФЫ АЭРОПОРТА " << name << L" ===\n";
        if (tariffs.empty()) {
            wcout << L"Тарифы отсутствуют.\n";
            return;
        }

        for (size_t i = 0; i < tariffs.size(); ++i) {
            wcout << i + 1 << L". ";
            tariffs[i].displayInfo();
        }
    }

    const vector<Tariff>& getTariffs() const { return tariffs; }
    const wstring& getName() const { return name; }
    size_t getTariffCount() const { return tariffs.size(); }
};

// -------------------- UI / Menu --------------------
void displayMenu() {
    wcout << L"\n=== СИСТЕМА УПРАВЛЕНИЯ ТАРИФАМИ АЭРОПОРТА ===\n";
    wcout << L"1. Добавить тариф\n";
    wcout << L"2. Показать все тарифы\n";
    wcout << L"3. Найти направление с максимальной стоимостью\n";
    wcout << L"4. Найти направление с максимальной базовой стоимостью\n";
    wcout << L"5. Выход\n";
}

shared_ptr<PricingStrategy> selectPricingStrategy() {
    wcout << L"\nВыберите стратегию ценообразования:\n";
    wcout << L"1. Без скидки\n";
    wcout << L"2. Фиксированная скидка\n";
    wcout << L"3. Процентная скидка\n";

    int choice = (int)readInt(L"Ваш выбор (1-3): ", 1, 3);

    switch (choice) {
    case 1:
        return make_shared<NoDiscountStrategy>();
    case 2: {
        double discount = readDouble(L"Введите размер фиксированной скидки (руб.): ", 0, 1000000);
        return make_shared<FixedDiscountStrategy>(discount);
    }
    case 3: {
        double percent = readDouble(L"Введите размер скидки в процентах (0-100): ", 0, 100);
        return make_shared<PercentageDiscountStrategy>(percent);
    }
    default:
        return make_shared<NoDiscountStrategy>();
    }
}

int main() {
    try {
        setupConsoleUnicode();

        wstring airportName = readWString(L"Введите название аэропорта: ");
        Airport airport(airportName);

        wcout << L"\nАэропорт '" << airportName << L"' создан успешно!\n";

        // Добавляем несколько демонстрационных тарифов
        airport.addTariff(Tariff(L"Москва", 5000.0, make_shared<NoDiscountStrategy>()));
        airport.addTariff(Tariff(L"Санкт-Петербург", 4500.0, make_shared<FixedDiscountStrategy>(500.0)));
        airport.addTariff(Tariff(L"Сочи", 6000.0, make_shared<PercentageDiscountStrategy>(10.0)));
        airport.addTariff(Tariff(L"Владивосток", 15000.0, make_shared<FixedDiscountStrategy>(2000.0)));

        while (true) {
            displayMenu();
            long choice = readInt(L"Выберите опцию: ", 1, 5);

            if (choice == 5) {
                wcout << L"Выход из программы.\n";
                break;
            }

            switch (choice) {
            case 1: { // Добавить тариф
                wstring destination = readWString(L"Введите название направления: ");
                double basePrice = readDouble(L"Введите базовую стоимость перевозки (руб.): ", 0.01, 1e9);
                auto strategy = selectPricingStrategy();

                airport.addTariff(Tariff(destination, basePrice, strategy));
                wcout << L"Тариф добавлен успешно!\n";
                break;
            }

            case 2: // Показать все тарифы
                airport.displayAllTariffs();
                break;

            case 3: { // Найти направление с максимальной стоимостью
                const Tariff* maxTariff = airport.findMaxPriceTariff();
                if (maxTariff) {
                    wcout << L"\n=== НАПРАВЛЕНИЕ С МАКСИМАЛЬНОЙ СТОИМОСТЬЮ ===\n";
                    maxTariff->displayInfo();
                }
                else {
                    wcout << L"Тарифы отсутствуют.\n";
                }
                break;
            }

            case 4: { // Найти направление с максимальной базовой стоимостью
                const Tariff* maxTariff = airport.findMaxBasePriceTariff();
                if (maxTariff) {
                    wcout << L"\n=== НАПРАВЛЕНИЕ С МАКСИМАЛЬНОЙ БАЗОВОЙ СТОИМОСТЬЮ ===\n";
                    maxTariff->displayInfo();
                }
                else {
                    wcout << L"Тарифы отсутствуют.\n";
                }
                break;
            }

            default:
                wcout << L"Неверный выбор.\n";
                break;
            }
        }

        // Финальная статистика
        wcout << L"\n=== ФИНАЛЬНАЯ СТАТИСТИКА АЭРОПОРТА '" << airport.getName() << L"' ===\n";
        wcout << L"Количество тарифов: " << airport.getTariffCount() << L"\n";

        const Tariff* maxPrice = airport.findMaxPriceTariff();
        if (maxPrice) {
            wcout << L"Самое дорогое направление: " << maxPrice->getDestination()
                << L" (" << maxPrice->getFinalPrice() << L" руб.)\n";
        }

    }
    catch (const InputException& ie) {
        wcerr << L"Ошибка ввода: " << ie.message << L"\n";
        return 2;
    }
    catch (const exception& ex) {
        wcerr << L"Ошибка: " << ex.what() << L"\n";
        return 1;
    }

    return 0;
}