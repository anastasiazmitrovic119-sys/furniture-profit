#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include <io.h>
#else
    #include <unistd.h>
#endif

#include "Interface.h"
#include "Utils.h"
#include <iostream>
#include <string>
#include <cctype>
#include <cstdlib>
#include <chrono>
#include <thread>
#include <stdexcept>

namespace FurnitureSalon {

    namespace {

        bool stdinIsTerminal() {
#if defined(_WIN32)
            return _isatty(_fileno(stdin)) != 0;
#else
            return isatty(STDIN_FILENO) != 0;
#endif
        }

        std::string repeatStr(const std::string& s, int n) {
            std::string out;
            for (int i = 0; i < n; ++i) out += s;
            return out;
        }

        std::string trim(const std::string& s) {
            std::size_t b = s.find_first_not_of(" \t");
            if (b == std::string::npos) return "";
            std::size_t e = s.find_last_not_of(" \t");
            return s.substr(b, e - b + 1);
        }

        void sleepMs(int ms) {
            std::this_thread::sleep_for(std::chrono::milliseconds(ms));
        }

        const int MENU_INNER = 53; 

    } 

    void Interface::enableANSI() {
#if defined(_WIN32)
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        GetConsoleMode(hOut, &mode);
        mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        SetConsoleMode(hOut, mode);
#endif
    }

    void Interface::setColor(int color) {
        switch (color) {
        case 4:  std::cout << "\033[38;2;188;143;143m"; break; 
        case 9:  std::cout << "\033[38;2;255;228;181m"; break; 
        case 10: std::cout << "\033[38;2;143;188;143m"; break; 
        case 11: std::cout << "\033[38;2;255;222;173m"; break; 
        case 12: std::cout << "\033[38;2;188;143;143m"; break; 
        case 13: std::cout << "\033[38;2;255;228;196m"; break; 
        case 14: std::cout << "\033[38;2;255;218;185m"; break; 
        case 15: std::cout << "\033[38;2;255;255;240m"; break; 
        default: std::cout << "\033[0m"; break;
        }
    }

    void Interface::clear() {
        std::cout << "\033[2J\033[3J\033[H" << std::flush;
    }

    void Interface::pressEnter() {
        std::cout << "\n\033[38;2;245;222;179m Нажмите Enter для возврата...\033[0m\n" << std::flush;
        if (!stdinIsTerminal()) return; 
        while (true) {
            int k = Utils::readKey();
            if (k == '\r' || k == '\n') break;
        }
    }

    void Interface::loading() {
        enableANSI();
        setColor(10);
        std::cout << std::endl << std::endl << " Загрузка данных: [";
        for (int i = 0; i < 15; i++) {
            std::cout << "■" << std::flush;
            sleepMs(60);
        }
        std::cout << "] 100%" << std::endl;
        setColor(7);
        sleepMs(500);
    }

    void Interface::banner(const std::string& title, int width) {
        std::cout << "\033[38;2;222;184;135m" << std::string(width, '*') << "\n"
                  << Utils::padCenter(title, width) << "\n"
                  << std::string(width, '*') << "\033[0m\n";
    }

    void Interface::success(const std::string& text) { setColor(10); std::cout << text << "\n"; setColor(7); }
    void Interface::error(const std::string& text)   { setColor(12); std::cout << text << "\n"; setColor(7); }
    void Interface::warning(const std::string& text) { setColor(14); std::cout << text << "\n"; setColor(7); }

    void Interface::printCell(const std::string& text, int colWidth) {
        std::string shown = Utils::truncateUtf8(text, colWidth > 2 ? colWidth - 2 : 1);
        int padding = colWidth - 1 - static_cast<int>(Utils::utf8Length(shown));
        if (padding < 0) padding = 0;
        std::cout << " " << shown << std::string(padding, ' ');
    }

    void Interface::printTable(const std::vector<std::string>& headers, const std::vector<int>& widths,
                               const std::vector<std::vector<Cell>>& rows) {
        const std::size_t n = widths.size();
        auto line = [&](const char* left, const char* mid, const char* right) {
            setColor(14);
            std::cout << left;
            for (std::size_t i = 0; i < n; ++i) {
                std::cout << repeatStr("═", widths[i]) << (i + 1 < n ? mid : right);
            }
            std::cout << "\n";
        };

        line("╔", "╦", "╗");
        setColor(14); std::cout << "║";
        for (std::size_t i = 0; i < n; ++i) {
            setColor(15); printCell(headers[i], widths[i]);
            setColor(14); std::cout << "║";
        }
        std::cout << "\n";
        line("╠", "╬", "╣");

        for (std::size_t r = 0; r < rows.size(); ++r) {
            if (r > 0) line("╠", "╬", "╣");
            setColor(14); std::cout << "║";
            for (std::size_t i = 0; i < n; ++i) {
                setColor(rows[r][i].color); printCell(rows[r][i].text, widths[i]);
                setColor(14); std::cout << "║";
            }
            std::cout << "\n";
        }
        line("╚", "╩", "╝");
        setColor(7);
    }

    std::vector<std::string> Interface::boxLines(const std::vector<std::string>& lines, int innerWidth) {
        std::vector<std::string> out;
        out.push_back("╔" + repeatStr("═", innerWidth + 2) + "╗");
        for (const auto& raw : lines) {
            if (raw == "---") {
                out.push_back("╠" + repeatStr("═", innerWidth + 2) + "╣");
                continue;
            }
            bool centered = !raw.empty() && raw[0] == '~';
            std::string text = Utils::truncateUtf8(centered ? raw.substr(1) : raw, innerWidth);
            std::string content = centered ? Utils::padCenter(text, innerWidth) : Utils::padUtf8(text, innerWidth);
            out.push_back("║ " + content + " ║");
        }
        out.push_back("╚" + repeatStr("═", innerWidth + 2) + "╝");
        return out;
    }

    void Interface::printBox(const std::vector<std::string>& lines, int color, int innerWidth) {
        setColor(color);
        for (const auto& l : boxLines(lines, innerWidth)) std::cout << l << "\n";
        setColor(7);
    }


    int Interface::menu(const std::string& title, const std::vector<std::string>& items, int maxChoice) {
        const std::string border(57, '-');
        while (true) {
            clear();
            std::cout << "\033[38;2;222;184;135m" << border << "\033[0m\n";
            std::cout << "\033[38;2;222;184;135m| \033[38;2;210;180;140m" << Utils::padCenter("======== " + title + " ========", MENU_INNER)
                      << "\033[38;2;222;184;135m |\033[0m\n";
            std::cout << "\033[38;2;222;184;135m" << border << "\033[0m\n";
            std::cout << "\033[38;2;222;184;135m| " << std::string(MENU_INNER, ' ') << " |\033[0m\n";
            for (const auto& item : items) {
                std::cout << "\033[38;2;222;184;135m| \033[38;2;245;222;179m" << Utils::padUtf8(item, MENU_INNER) << "\033[38;2;222;184;135m |\033[0m\n";
            }
            std::cout << "\033[38;2;222;184;135m| " << std::string(MENU_INNER, ' ') << " |\033[0m\n";
            std::cout << "\033[38;2;222;184;135m" << border << "\033[0m\n >> " << std::flush;

            std::string input = trim(readLine());
            try {
                std::size_t pos = 0;
                int v = std::stoi(input, &pos);
                if (pos == input.size() && v >= 0 && v <= maxChoice) return v;
            } catch (const std::exception&) {}

            error("\n Ошибка! Выберите от 0 до " + std::to_string(maxChoice) + ".");
            pressEnter();
        }
    }

    int Interface::mainMenu() {
        return menu("ГЛАВНОЕ МЕНЮ",
            { "1. Вход в систему", "2. Регистрация", "0. Выход" }, 2);
    }

    int Interface::adminPanel() {
        return menu("МЕНЮ АДМИНА", {
            "1. Товары",
            "2. Поставщики",
            "3. Пользователи",
            "4. Продажи и отчёты",
            "0. Выход из аккаунта" }, 4);
    }

    int Interface::productsMenu() {
        return menu("ТОВАРЫ", {
            "1. Добавление товара",
            "2. Просмотр каталога",
            "3. Удаление товара",
            "4. Редактирование товара",
            "5. Сортировка каталога",
            "6. Поиск и фильтрация",
            "0. Назад" }, 6);
    }

    int Interface::suppliersMenu() {
        return menu("ПОСТАВЩИКИ", {
            "1. Добавление поставщика",
            "2. Удаление поставщика",
            "3. Редактирование поставщика",
            "4. Просмотр всех поставщиков",
            "0. Назад" }, 4);
    }

    int Interface::salesMenu() {
        return menu("ПРОДАЖИ И ОТЧЁТЫ", {
            "1. Журнал покупок",
            "2. Отчёты по прибыли",
            "3. Хиты продаж (ТОП-5 по прибыли)",
            "0. Назад" }, 3);
    }

    int Interface::sellerPanel() {
        return menu("МЕНЮ КЛИЕНТА", {
            "1. Просмотр каталога",
            "2. Купить мебель",
            "3. Пополнить баланс",
            "4. Мои покупки",
            "5. Поиск и фильтрация",
            "6. Хиты продаж (ТОП-5)",
            "7. Мой профиль",
            "0. Выход из аккаунта" }, 7);
    }

    int Interface::sortMenu() {
        return menu("СОРТИРОВКА", {
            "1. По ID товара",
            "2. По названию (А-Я)",
            "3. По цене (от дешёвых)",
            "4. По прибыли с единицы (по убыванию)",
            "5. По остатку на складе (от меньшего)",
            "0. Назад без сортировки" }, 5);
    }

    int Interface::searchMenu() {
        return menu("ПОИСК И ФИЛЬТРАЦИЯ", {
            "1. Поиск по названию",
            "2. Поиск по поставщику",
            "3. Фильтр по категории",
            "4. Фильтр по диапазону цены",
            "5. Только товары в наличии",
            "0. Назад" }, 5);
    }

    int Interface::usersManagementMenu() {
        return menu("УПРАВЛЕНИЕ ПОЛЬЗОВАТЕЛЯМИ", {
            "1. Заявки на регистрацию",
            "2. Заявки на пополнение баланса",
            "3. Редактировать логин пользователя",
            "4. Список пользователей",
            "5. Удалить пользователя",
            "0. Назад" }, 5);
    }

    int Interface::reportsMenu() {
        return menu("ОТЧЁТЫ ПО ПРИБЫЛИ", {
            "1. Прибыль за период",
            "2. Прибыль по месяцам года",
            "3. Прибыль по клиентам",
            "0. Назад" }, 3);
    }


    std::string Interface::readLine() {
        std::string s;
        if (!std::getline(std::cin, s)) {
            setColor(7);
            std::cout << "\n";
            std::exit(0);
        }
        if (!s.empty() && s.back() == '\r') s.pop_back();
        return s;
    }

    int Interface::proverkaInt(int minVal, int maxVal) {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) continue;
            try {
                std::size_t pos = 0;
                int v = std::stoi(input, &pos);
                if (pos != input.length()) throw std::invalid_argument("extra");
                if (v < minVal || v > maxVal) {
                    setColor(12);
                    std::cout << " Ошибка! Значение должно быть от " << minVal << " до " << maxVal << ": ";
                    setColor(7);
                } else {
                    return v;
                }
            } catch (const std::exception&) {
                setColor(12);
                std::cout << " Ошибка! Введите корректное целое число: ";
                setColor(7);
            }
        }
    }

    double Interface::proverkaPrice(double minVal, double maxVal) {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) continue;
            for (auto& ch : input) if (ch == ',') ch = '.';
            try {
                std::size_t pos = 0;
                double v = std::stod(input, &pos);
                if (pos != input.length()) throw std::invalid_argument("extra");
                if (v < minVal || v > maxVal) {
                    setColor(12);
                    std::cout << " Ошибка! Значение должно быть от " << Utils::formatNumber(minVal)
                              << " до " << Utils::formatNumber(maxVal) << ": ";
                    setColor(7);
                } else {
                    return v;
                }
            } catch (const std::exception&) {
                setColor(12);
                std::cout << " Ошибка! Введите корректное число (только цифры и точка): ";
                setColor(7);
            }
        }
    }

    std::string Interface::getString(int maxLen) {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) {
                setColor(12); std::cout << " Ошибка! Поле не может быть пустым! Введите текст: "; setColor(7);
                continue;
            }
            if (input.find(';') != std::string::npos) {
                setColor(12); std::cout << " Ошибка! Символ ';' использовать нельзя: "; setColor(7);
                continue;
            }
            int visibleLen = static_cast<int>(Utils::utf8Length(input));
            if (visibleLen > maxLen - 1) {
                setColor(12);
                std::cout << " Ошибка! Максимум " << maxLen - 1 << " символов! Вы ввели " << visibleLen << ". Повторите: ";
                setColor(7);
                continue;
            }
            return input;
        }
    }

    std::string Interface::getLoginString() {
        while (true) {
            std::string input = trim(readLine());
            if (input == "0") return input;  
            if (input.empty()) {
                setColor(12); std::cout << " Ошибка! Логин не может быть пустым: "; setColor(7); continue;
            }
            if (input.length() < 4) {
                setColor(12); std::cout << " Ошибка! Логин должен содержать минимум 4 символа: "; setColor(7); continue;
            }
            if (input.length() >= 26) {
                setColor(12); std::cout << " Ошибка! Логин слишком длинный (макс 25 символов): "; setColor(7); continue;
            }
            bool validChars = true, hasLetter = false;
            for (char c : input) {
                bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
                bool digit = (c >= '0' && c <= '9');
                if (!(letter || digit || c == '_')) { validChars = false; break; }
                if (letter) hasLetter = true;
            }
            if (!validChars) {
                setColor(12); std::cout << " Ошибка! Разрешены только английские буквы, цифры и '_': "; setColor(7); continue;
            }
            if (!hasLetter) {
                setColor(12); std::cout << " Ошибка! Логин должен содержать хотя бы одну английскую букву: "; setColor(7); continue;
            }
            return input;
        }
    }

    std::string Interface::getPassword() {
        if (!stdinIsTerminal()) {
            while (true) {
                std::string line = trim(readLine());
                bool ok = line.size() == 8;
                for (char c : line) if (!std::isdigit(static_cast<unsigned char>(c))) ok = false;
                if (ok) return line;
                setColor(12); std::cout << " Ошибка! Пароль — ровно 8 цифр: "; setColor(7);
            }
        }
        std::string pass;
        while (true) {
            int ch = Utils::readKey();
            if (ch == '\r' || ch == '\n') {
                if (pass.length() == 8) break;
            } else if (ch == '\b' || ch == 127) {
                if (!pass.empty()) { std::cout << "\b \b" << std::flush; pass.pop_back(); }
            } else if (pass.length() < 8 && std::isdigit(ch)) {
                pass += static_cast<char>(ch);
                std::cout << '*' << std::flush;
            }
        }
        std::cout << "\n";
        return pass;
    }

    std::string Interface::getPhone() {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) continue;
            if (input.length() != 13 || input.substr(0, 4) != "+375") {
                setColor(12); std::cout << " Ошибка! Формат номера: +375XXXXXXXXX (13 символов): "; setColor(7);
                continue;
            }
            bool allDigits = true;
            for (int i = 4; i < 13; i++) if (!std::isdigit(static_cast<unsigned char>(input[i]))) allDigits = false;
            if (!allDigits) {
                setColor(12); std::cout << " Ошибка! После +375 должны идти 9 цифр: "; setColor(7);
                continue;
            }
            return input;
        }
    }

    std::string Interface::getName(bool canBeEmpty) {
        const std::string badChars = "0123456789!@#$%^&*()_+=[]{}|\\:;\"'<>,.?/~`";
        while (true) {
            std::string input = trim(readLine());
            if (input.empty() && canBeEmpty) return "-";
            if (input.empty()) continue;
            bool valid = true;
            for (char c : input) if (badChars.find(c) != std::string::npos) valid = false;
            if (!valid) {
                setColor(12); std::cout << " Ошибка! Разрешены только буквы и дефис: "; setColor(7);
                continue;
            }
            if (Utils::utf8Length(input) > 29) {
                setColor(12); std::cout << " Ошибка! Максимум 29 символов: "; setColor(7);
                continue;
            }
            return input;
        }
    }

    std::string Interface::proverkaDate() {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) continue;
            if (input.length() != 10 || input[2] != '.' || input[5] != '.') {
                setColor(12); std::cout << " Ошибка! Формат дд.мм.гггг: "; setColor(7); continue;
            }
            bool digitsOnly = true;
            for (int i = 0; i < 10; i++) {
                if (i == 2 || i == 5) continue;
                if (!std::isdigit(static_cast<unsigned char>(input[i]))) digitsOnly = false;
            }
            if (!digitsOnly) {
                setColor(12); std::cout << " Ошибка! Только цифры и точки: "; setColor(7); continue;
            }
            int d = std::stoi(input.substr(0, 2));
            int m = std::stoi(input.substr(3, 2));
            int y = std::stoi(input.substr(6, 4));
            if (m < 1 || m > 12) {
                setColor(12); std::cout << " Ошибка! Месяц 01-12: "; setColor(7); continue;
            }
            if (!Utils::isValidDate(d, m, y)) {
                setColor(12); std::cout << " Ошибка! Такой даты не существует: "; setColor(7); continue;
            }
            if (y < 2020 || y > 2100) {
                setColor(12); std::cout << " Ошибка! Год должен быть от 2020 до 2100: "; setColor(7); continue;
            }
            return input;
        }
    }

    int Interface::proverkaID7() {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) continue;
            if (input.length() != 7) {
                setColor(12); std::cout << " Ошибка! ID должен состоять ровно из 7 цифр: "; setColor(7); continue;
            }
            bool allDigits = true;
            for (char c : input) if (!std::isdigit(static_cast<unsigned char>(c))) allDigits = false;
            if (!allDigits) {
                setColor(12); std::cout << " Ошибка! ID может содержать только цифры: "; setColor(7); continue;
            }
            int finalId = std::stoi(input);
            if (finalId == 0) {
                setColor(12); std::cout << " Ошибка! ID не может состоять из одних нулей! Введите другой: "; setColor(7); continue;
            }
            return finalId;
        }
    }

    int Interface::proverkaID4() {
        while (true) {
            std::string input = trim(readLine());
            if (input.empty()) continue;
            if (input.length() != 4) {
                setColor(12); std::cout << " Ошибка! ID должен состоять ровно из 4 цифр (например 0001): "; setColor(7); continue;
            }
            bool allDigits = true;
            for (char c : input) if (!std::isdigit(static_cast<unsigned char>(c))) allDigits = false;
            if (!allDigits) {
                setColor(12); std::cout << " Ошибка! ID может содержать только цифры: "; setColor(7); continue;
            }
            int finalId = std::stoi(input);
            if (finalId == 0) {
                setColor(12); std::cout << " Ошибка! ID не может состоять из одних нулей! Введите другой: "; setColor(7); continue;
            }
            return finalId;
        }
    }

} 
