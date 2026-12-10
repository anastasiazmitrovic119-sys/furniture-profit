#include "Logic.h"
#include "Interface.h"
#include "DataManager.h"
#include "ProductFactory.h"
#include "Report.h"
#include "Utils.h"
#include "Exceptions.h"
#include <iostream>
#include <map>
#include <algorithm>
#include <cmath>

namespace FurnitureSalon {

    using Cell = Interface::Cell;
    using std::cout;

    namespace {

        DataManager& dm() { return DataManager::getInstance(); }

        void persist() {
            try {
                dm().saveAll();
            } catch (const SalonException& ex) {
                Interface::error(std::string(" ") + ex.what());
            }
        }

        bool confirm(const std::string& question) {
            cout << " " << question << " (1 - Да, 0 - Нет): ";
            return Interface::proverkaInt(0, 1) == 1;
        }

        std::shared_ptr<Product> findProduct(int id) {
            return dm().getProducts().findFirst([id](const Product& p) { return p.getId() == id; });
        }

        std::shared_ptr<Supplier> findSupplier(int id) {
            return dm().getSuppliers().findFirst([id](const Supplier& s) { return s.getId() == id; });
        }

        std::shared_ptr<Employee> findEmployee(const std::string& login) {
            return dm().getEmployees().findFirst([&login](const Employee& e) { return e.getLogin() == login; });
        }

        std::string supplierName(int id) {
            auto s = findSupplier(id);
            return s ? s->getName() : "—";
        }

        int productsOfSupplier(int supplierId) {
            return static_cast<int>(dm().getProducts().find(
                [supplierId](const Product& p) { return p.getSupplierId() == supplierId; }).size());
        }

        std::string sellerDisplay(const std::string& login) {
            auto e = findEmployee(login);
            return e ? e->fullName() : login;
        }

        struct Totals {
            int sales = 0;
            int units = 0;
            double revenue = 0.0;
            double cost = 0.0;
            double profit = 0.0;
            void add(const Sale& s) {
                ++sales;
                units += s.getQuantity();
                revenue += s.revenue();
                cost += s.cost();
                profit += s.profit();
            }
        };

        struct ByIdStrategy {
            bool operator()(const Product& a, const Product& b) const { return a.getId() < b.getId(); }
        };
        struct ByNameStrategy {
            bool operator()(const Product& a, const Product& b) const {
                return Utils::toLowerUtf8(a.getName()) < Utils::toLowerUtf8(b.getName());
            }
        };
        struct ByPriceStrategy {
            bool operator()(const Product& a, const Product& b) const { return a.getRetailPrice() < b.getRetailPrice(); }
        };
        struct ByProfitDescStrategy {
            bool operator()(const Product& a, const Product& b) const { return b < a; } 
        };
        struct ByStockStrategy {
            bool operator()(const Product& a, const Product& b) const { return a.getQuantity() < b.getQuantity(); }
        };

        void printProductsTable(const std::vector<std::shared_ptr<Product>>& list, bool full) {
            std::vector<std::vector<Cell>> rows;
            for (const auto& p : list) {
                int stockColor = p->getQuantity() == 0 ? 12 : (p->getQuantity() <= 2 ? 14 : 7);
                std::vector<Cell> row;
                row.push_back(Cell(Utils::zeroPad(p->getId(), 7)));
                row.push_back(Cell(p->getName()));
                row.push_back(Cell(p->category()));
                row.push_back(Cell(supplierName(p->getSupplierId())));
                if (full) row.push_back(Cell(Utils::formatNumber(p->getPurchasePrice())));
                row.push_back(Cell(Utils::formatNumber(p->getRetailPrice())));
                row.push_back(Cell(std::to_string(p->getQuantity()), stockColor));
                if (full) {
                    double pr = p->profitPerUnit();
                    row.push_back(Cell(Utils::formatNumber(pr), pr < 0 ? 12 : 10));
                }
                rows.push_back(row);
            }
            if (full)
                Interface::printTable({ "ID", "Название", "Категория", "Поставщик", "Закупка", "Цена", "Остаток", "Прибыль/ед." },
                                      { 9, 26, 18, 18, 10, 10, 9, 14 }, rows);
            else
                Interface::printTable({ "ID", "Название", "Категория", "Поставщик", "Цена", "Остаток" },
                                      { 9, 28, 18, 20, 12, 10 }, rows);
        }

        void printSuppliersTable(const std::vector<std::shared_ptr<Supplier>>& list) {
            std::vector<std::vector<Cell>> rows;
            for (const auto& s : list) {
                rows.push_back({ Cell(Utils::zeroPad(s->getId(), 4)), Cell(s->getName()), Cell(s->getCity()),
                                 Cell(s->getPhone()), Cell(std::to_string(productsOfSupplier(s->getId()))) });
            }
            Interface::printTable({ "ID", "Название", "Город", "Телефон", "Товаров" },
                                  { 8, 30, 20, 17, 10 }, rows);
        }

        void printSalesTable(const std::vector<std::shared_ptr<Sale>>& list, bool showSeller) {
            std::vector<std::vector<Cell>> rows;
            for (const auto& s : list) {
                double pr = s->profit();
                std::vector<Cell> row;
                row.push_back(Cell(Utils::zeroPad(s->getId(), 7)));
                row.push_back(Cell(s->getDate()));
                row.push_back(Cell(s->getProductName()));
                row.push_back(Cell(std::to_string(s->getQuantity())));
                row.push_back(Cell(Utils::formatNumber(s->getUnitPrice())));
                row.push_back(Cell(Utils::formatNumber(s->getDiscountPercent()) + "%"));
                row.push_back(Cell(Utils::formatNumber(s->revenue())));
                row.push_back(Cell(Utils::formatNumber(pr), pr < 0 ? 12 : 10));
                if (showSeller) row.push_back(Cell(s->getSeller()));
                rows.push_back(row);
            }
            if (showSeller)
                Interface::printTable({ "№", "Дата", "Товар", "Кол.", "Цена", "Скидка", "Сумма", "Прибыль", "Покупатель" },
                                      { 9, 12, 24, 6, 10, 9, 11, 11, 16 }, rows);
            else
                Interface::printTable({ "№", "Дата", "Товар", "Кол.", "Цена", "Скидка", "Сумма", "Прибыль" },
                                      { 9, 12, 28, 7, 11, 9, 12, 12 }, rows);
        }

        void printTotalsLine(const Totals& t) {
            Interface::setColor(10);
            cout << " Продаж: " << t.sales << " | Продано единиц: " << t.units
                 << " | Выручка: " << Utils::formatNumber(t.revenue) << " руб."
                 << " | Прибыль: " << Utils::formatNumber(t.profit) << " руб.\n";
            Interface::setColor(7);
        }

        std::vector<std::shared_ptr<Sale>> salesOf(const std::string& login) {
            return dm().getSales().find([&login](const Sale& s) { return s.getSeller() == login; });
        }

        std::vector<std::string> buildReceipt(const Sale& sale, const Employee& buyer) {
            return {
                "~МЕБЕЛЬНЫЙ САЛОН «УЮТ»",
                "~ЧЕК ПОКУПКИ № " + Utils::zeroPad(sale.getId(), 7),
                "---",
                "Дата:          " + sale.getDate(),
                "Покупатель:    " + buyer.fullName(),
                "---",
                "Товар:         " + sale.getProductName(),
                "Категория:     " + sale.getCategory(),
                "Цена за ед.:   " + Utils::formatNumber(sale.getUnitPrice()) + " руб.",
                "Количество:    " + std::to_string(sale.getQuantity()),
                "---",
                "ИТОГО К ОПЛАТЕ: " + Utils::formatNumber(sale.revenue()) + " руб.",
                "---",
                "~Спасибо за покупку!"
            };
        }

    } 


    bool Logic::startup() {
        try {
            dm().loadAll();
            return true;
        } catch (const SalonException& ex) {
            Interface::error(std::string("\n Ошибка загрузки данных: ") + ex.what());
            Interface::warning(" Проверьте файлы данных рядом с программой или удалите повреждённый файл.");
            Interface::pressEnter();
            return false;
        }
    }

    void Logic::shutdown() { persist(); }


    void Logic::registerUser() {
        Interface::clear();
        Interface::banner("РЕГИСТРАЦИЯ");

        cout << " Придумайте Логин (0 - отмена): ";
        std::string login;
        while (true) {
            login = Interface::getLoginString();
            if (login == "0") return;
            if (login == "admin" || findEmployee(login)) {
                Interface::error(" Ошибка! Логин занят! Введите другой: ");
                cout << " ";
            } else break;
        }

        std::string rawPass;
        while (true) {
            cout << " Придумайте Пароль (строго 8 цифр): ";
            rawPass = Interface::getPassword();
            cout << " Повторите Пароль: ";
            std::string again = Interface::getPassword();
            if (rawPass == again) break;
            Interface::error(" Ошибка! Пароли не совпадают! Повторите.");
        }

        cout << " Телефон (Формат +375XXXXXXXXX): ";
        std::string phone;
        while (true) {
            phone = Interface::getPhone();
            bool exists = !dm().getEmployees().find([&phone](const Employee& e) { return e.getPhone() == phone; }).empty();
            if (exists) {
                Interface::error(" Ошибка! Этот телефон уже зарегистрирован! Введите другой: ");
            } else break;
        }

        cout << " Фамилия: ";
        std::string lastName = Interface::getName(false);
        cout << " Имя: ";
        std::string firstName = Interface::getName(false);
        cout << " Отчество (нажмите Enter, если нет): ";
        std::string patronymic = Interface::getName(true);

        try {
            dm().getEmployees().add(std::make_shared<Client>(
                login, Utils::PasswordHasher::hash(rawPass), phone, lastName, firstName, patronymic, false));
        } catch (const SalonException& ex) {
            Interface::error(std::string("\n ") + ex.what());
            Interface::pressEnter();
            return;
        }
        persist();

        Interface::success("\n Успех! Заявка отправлена! Ожидайте подтверждения администратором.");
        Interface::pressEnter();
    }

    std::shared_ptr<Employee> Logic::loginUser() {
        Interface::clear();
        Interface::banner("ВХОД");

        cout << " Логин: ";
        std::string login = Interface::getString(30);
        cout << " Пароль: ";
        std::string rawPass = Interface::getPassword();
        std::string hashed = Utils::PasswordHasher::hash(rawPass);

        try {
            auto e = findEmployee(login);
            if (!e || !e->checkPassword(hashed)) throw AuthException("неверный логин или пароль");
            if (!e->isApproved()) {
                Interface::warning("\n Ваша заявка еще на рассмотрении у администратора.");
                Interface::pressEnter();
                return nullptr;
            }
            return e;
        } catch (const AuthException&) {
            Interface::error("\n Ошибка! Неверный логин или пароль.");
            Interface::pressEnter();
            return nullptr;
        }
    }

    void Logic::manageRegistrations() {
        while (true) {
            Interface::clear();
            cout << "\033[38;2;222;184;135m*** ЗАЯВКИ НА РЕГИСТРАЦИЮ ***\033[0m\n\n";

            auto pending = dm().getEmployees().findFirst([](const Employee& e) { return !e.isApproved(); });
            if (!pending) {
                cout << " Новых заявок нет.\n";
                Interface::pressEnter();
                return;
            }

            cout << " ----------------------------------\n";
            cout << " Логин:   "; Interface::setColor(11); cout << pending->getLogin() << "\n"; Interface::setColor(7);
            cout << " Телефон: "; Interface::setColor(11); cout << pending->getPhone() << "\n"; Interface::setColor(7);
            cout << " ФИО:     "; Interface::setColor(11); cout << pending->fullName() << "\n"; Interface::setColor(7);
            cout << " ----------------------------------\n\n";
            Interface::setColor(14);
            cout << " 1 - Принять (Клиент)\n 2 - Принять (Админ)\n 3 - Отказать\n 0 - Прервать и выйти в меню\n";
            cout << " Ваш выбор: ";
            Interface::setColor(7);

            int choice = Interface::proverkaInt(0, 3);
            if (choice == 0) return;

            if (choice == 1) {
                pending->approve();
                Interface::success("\n Успех! Пользователь принят!");
            } else if (choice == 2) {
                auto admin = std::make_shared<Administrator>(pending->getLogin(), pending->getPasswordHash(),
                    pending->getPhone(), pending->getLastName(), pending->getFirstName(), pending->getPatronymic(), true);
                std::string login = pending->getLogin();
                dm().getEmployees().removeIf([&login](const Employee& e) { return e.getLogin() == login; });
                dm().getEmployees().add(admin);
                Interface::success("\n Успех! Пользователь принят как администратор!");
            } else {
                std::string login = pending->getLogin();
                dm().getEmployees().removeIf([&login](const Employee& e) { return e.getLogin() == login; });
                Interface::error("\n Заявка отклонена.");
            }
            persist();
            Interface::pressEnter();
        }
    }

    void Logic::showEmployees() {
        Interface::clear();
        Interface::banner("ПОЛЬЗОВАТЕЛИ", 57);
        std::vector<std::vector<Cell>> rows;
        for (const auto& e : dm().getEmployees().all()) {
            rows.push_back({ Cell(e->getLogin()), Cell(e->fullName()), Cell(e->getPhone()), Cell(e->roleName()),
                             e->isApproved() ? Cell("Одобрен", 10) : Cell("Ожидает", 14),
                             Cell(Utils::formatNumber(e->getBalance())),
                             Cell(std::to_string(salesOf(e->getLogin()).size())) });
        }
        Interface::printTable({ "Логин", "ФИО", "Телефон", "Роль", "Статус", "Баланс", "Покупок" },
                              { 18, 30, 17, 15, 10, 11, 9 }, rows);
        Interface::success(" Всего пользователей: " + std::to_string(dm().getEmployees().count()));
    }

    void Logic::editUserLogin() {
        Interface::clear();
        showEmployees();
        cout << "\n Введите текущий логин пользователя (0 - отмена): ";
        std::string oldLogin = Interface::getLoginString();
        if (oldLogin == "0") return;
        auto e = findEmployee(oldLogin);
        if (!e) { Interface::error("\n Ошибка! Пользователь не найден."); Interface::pressEnter(); return; }
        if (oldLogin == "admin") { Interface::error("\n Ошибка! Логин главного администратора менять нельзя."); Interface::pressEnter(); return; }

        cout << " Введите новый логин (0 - отмена): ";
        std::string newLogin;
        while (true) {
            newLogin = Interface::getLoginString();
            if (newLogin == "0") return;
            if (newLogin == "admin" || findEmployee(newLogin)) Interface::error(" Ошибка! Логин занят! Введите другой: ");
            else break;
        }

        try {
            e->setLogin(newLogin);
            for (const auto& s : dm().getSales().all())
                if (s->getSeller() == oldLogin) s->setSeller(newLogin);
        } catch (const SalonException& ex) {
            Interface::error(std::string("\n ") + ex.what());
            Interface::pressEnter();
            return;
        }
        persist();
        Interface::success("\n Успех! Логин изменён.");
        Interface::pressEnter();
    }

    void Logic::deleteEmployee(const std::shared_ptr<Employee>& current) {
        Interface::clear();
        showEmployees();
        cout << "\n Введите логин сотрудника для удаления (0 - отмена): ";
        std::string login = Interface::getLoginString();
        if (login == "0") return;
        auto e = findEmployee(login);
        if (!e) { Interface::error("\n Ошибка! Пользователь не найден."); Interface::pressEnter(); return; }
        if (login == "admin" || login == current->getLogin()) {
            Interface::error("\n Ошибка! Нельзя удалить главного администратора или самого себя.");
            Interface::pressEnter();
            return;
        }
        if (!confirm("Удалить сотрудника " + e->fullName() + "?")) return;
        dm().getEmployees().removeIf([&login](const Employee& x) { return x.getLogin() == login; });
        persist();
        Interface::success("\n Сотрудник удалён.");
        Interface::pressEnter();
    }


    int Logic::getProductsCount() { return static_cast<int>(dm().getProducts().count()); }

    void Logic::showCatalog(bool fullView) {
        Interface::clear();
        Interface::banner("КАТАЛОГ ТОВАРОВ", 57);
        if (dm().getProducts().empty()) {
            Interface::warning("\n Каталог пока пуст. Товаров еще нет!");
            Interface::pressEnter();
            return;
        }
        cout << "\n";
        printProductsTable(dm().getProducts().all(), fullView);
        Interface::success(" Всего записей: " + std::to_string(dm().getProducts().count()));
        Interface::pressEnter();
    }

    void Logic::addProduct() {
        Interface::clear();
        Interface::banner("ДОБАВЛЕНИЕ ТОВАРА");
        if (dm().getSuppliers().empty()) {
            Interface::warning("\n Сначала добавьте хотя бы одного поставщика!");
            Interface::pressEnter();
            return;
        }

        cout << "\n 1 - Мягкая мебель\n 2 - Корпусная мебель\n 0 - Отмена\n Тип товара: ";
        int type = Interface::proverkaInt(0, 2);
        if (type == 0) return;

        cout << " ID товара (7 цифр, например 0000001): ";
        int id;
        while (true) {
            id = Interface::proverkaID7();
            if (findProduct(id)) Interface::error(" Ошибка! Товар с таким ID уже существует! Введите другой: ");
            else break;
        }

        cout << " Название: ";
        std::string name = Interface::getString(40);

        cout << "\n";
        printSuppliersTable(dm().getSuppliers().all());
        cout << " ID поставщика (4 цифры): ";
        int supplierId;
        while (true) {
            supplierId = Interface::proverkaID4();
            if (!findSupplier(supplierId)) Interface::error(" Ошибка! Поставщик не найден! Введите другой ID: ");
            else break;
        }

        cout << " Закупочная цена, руб.: ";
        double purchase = Interface::proverkaPrice(0.01, 10000000.0);
        cout << " Розничная цена, руб.: ";
        double retail = Interface::proverkaPrice(0.01, 10000000.0);
        cout << " Количество на складе: ";
        int qty = Interface::proverkaInt(0, 100000);
        cout << " Материал: ";
        std::string material = Interface::getString(30);
        cout << " Гарантия, мес. (0-120): ";
        int warranty = Interface::proverkaInt(0, 120);

        std::unique_ptr<Product> product;
        try {
            if (type == 1) {
                cout << " Тип обивки: ";
                std::string fabric = Interface::getString(30);
                cout << " Затраты на комплектацию на 1 шт., руб.: ";
                double fitting = Interface::proverkaPrice(0.0, 1000000.0);
                product = ProductFactory::createUpholstered(id, name, purchase, retail, qty, supplierId,
                                                            material, warranty, fabric, fitting);
            } else {
                cout << " Тип плитного материала: ";
                std::string board = Interface::getString(30);
                cout << " Затраты на сборку и доставку на 1 шт., руб.: ";
                double assembly = Interface::proverkaPrice(0.0, 1000000.0);
                product = ProductFactory::createCabinet(id, name, purchase, retail, qty, supplierId,
                                                        material, warranty, board, assembly);
            }
        } catch (const SalonException& ex) {
            Interface::error(std::string("\n ") + ex.what());
            Interface::pressEnter();
            return;
        }

        double profit = product->profitPerUnit();
        dm().getProducts().add(std::shared_ptr<Product>(std::move(product)));
        persist();

        Interface::success("\n Успех! Товар добавлен в каталог!");
        cout << " Прибыль с единицы товара: " << Utils::formatNumber(profit) << " руб.\n";
        if (profit <= 0) Interface::warning(" Внимание! Товар продаётся без прибыли или в убыток!");
        Interface::pressEnter();
    }

    void Logic::deleteProduct() {
        Interface::clear();
        Interface::banner("УДАЛЕНИЕ ТОВАРА");
        cout << "\n";
        printProductsTable(dm().getProducts().all(), true);
        cout << "\n Введите ID товара для удаления (или 0 для отмены): ";
        int id = Interface::proverkaInt(0, 9999999);
        if (id == 0) return;
        auto p = findProduct(id);
        if (!p) { Interface::error("\n Ошибка! Товар не найден."); Interface::pressEnter(); return; }
        if (!confirm("Удалить товар «" + p->getName() + "»?")) return;
        dm().getProducts().removeIf([id](const Product& x) { return x.getId() == id; });
        persist();
        Interface::success("\n Успех! Товар удалён (история продаж сохранена).");
        Interface::pressEnter();
    }

    void Logic::editProduct() {
        Interface::clear();
        Interface::banner("РЕДАКТИРОВАНИЕ ТОВАРА");
        cout << "\n";
        printProductsTable(dm().getProducts().all(), true);
        cout << "\n Введите ID товара для редактирования (или 0 для отмены): ";
        int id = Interface::proverkaInt(0, 9999999);
        if (id == 0) return;
        auto product = findProduct(id);
        if (!product) { Interface::error("\n Ошибка! Товар не найден."); Interface::pressEnter(); return; }

        while (true) {
            Interface::clear();
            Interface::banner("РЕДАКТИРОВАНИЕ ТОВАРА");
            cout << "\n";
            printProductsTable({ product }, true);

            std::vector<std::string> fields = { "Название", "Закупочная цена", "Розничная цена",
                                                "Количество на складе", "Поставщик" };
            auto extraNames = product->extraFieldNames();
            auto extraValues = product->extraFieldValues();
            for (const auto& n : extraNames) fields.push_back(n);

            Interface::setColor(14);
            cout << "\n Что изменить?\n";
            for (std::size_t i = 0; i < fields.size(); ++i) {
                cout << " " << (i + 1) << " - " << fields[i];
                if (i >= 5) cout << "  (сейчас: " << extraValues[i - 5] << ")";
                cout << "\n";
            }
            cout << " 0 - Назад\n Ваш выбор: ";
            Interface::setColor(7);
            int choice = Interface::proverkaInt(0, static_cast<int>(fields.size()));
            if (choice == 0) return;

            try {
                cout << " Новое значение: ";
                if (choice == 1) {
                    product->setName(Interface::getString(40));
                } else if (choice == 2) {
                    product->setPurchasePrice(Interface::proverkaPrice(0.01, 10000000.0));
                } else if (choice == 3) {
                    product->setRetailPrice(Interface::proverkaPrice(0.01, 10000000.0));
                } else if (choice == 4) {
                    product->setQuantity(Interface::proverkaInt(0, 100000));
                } else if (choice == 5) {
                    cout << "\n";
                    printSuppliersTable(dm().getSuppliers().all());
                    cout << " ID поставщика (4 цифры): ";
                    int sid;
                    while (true) {
                        sid = Interface::proverkaID4();
                        if (!findSupplier(sid)) Interface::error(" Ошибка! Поставщик не найден! Введите другой ID: ");
                        else break;
                    }
                    product->setSupplierId(sid);
                } else {
                    product->setExtraField(static_cast<std::size_t>(choice - 6), Interface::getString(40));
                }
            } catch (const SalonException& ex) {
                Interface::error(std::string("\n ") + ex.what());
                Interface::pressEnter();
                continue;
            }
            persist();
            Interface::success("\n Успех! Данные обновлены.");
            Interface::pressEnter();
        }
    }

    void Logic::sortProducts() {
        int choice = Interface::sortMenu();
        if (choice == 0) return;

        auto& products = dm().getProducts();
        if (choice == 1) products.sortBy(ByIdStrategy());
        else if (choice == 2) products.sortBy(ByNameStrategy());
        else if (choice == 3) products.sortBy(ByPriceStrategy());
        else if (choice == 4) products.sortBy(ByProfitDescStrategy());
        else if (choice == 5) products.sortBy(ByStockStrategy());
        persist();

        Interface::clear();
        Interface::banner("СОРТИРОВКА", 57);
        cout << "\n";
        printProductsTable(products.all(), true);
        Interface::success(" Каталог отсортирован!");
        Interface::pressEnter();
    }

    void Logic::searchProducts(bool fullView) {
        while (true) {
            int choice = Interface::searchMenu();
            if (choice == 0) return;

            Interface::clear();
            Interface::banner("ПОИСК И ФИЛЬТРАЦИЯ", 57);
            std::vector<std::shared_ptr<Product>> found;
            auto& products = dm().getProducts();

            if (choice == 1) {
                cout << "\n Введите часть названия: ";
                std::string q = Utils::toLowerUtf8(Interface::getString(40));
                found = products.find([&q](const Product& p) {
                    return Utils::toLowerUtf8(p.getName()).find(q) != std::string::npos; });
            } else if (choice == 2) {
                cout << "\n Введите часть названия поставщика: ";
                std::string q = Utils::toLowerUtf8(Interface::getString(40));
                found = products.find([&q](const Product& p) {
                    return Utils::toLowerUtf8(supplierName(p.getSupplierId())).find(q) != std::string::npos; });
            } else if (choice == 3) {
                cout << "\n 1 - Мягкая мебель\n 2 - Корпусная мебель\n Ваш выбор: ";
                int c = Interface::proverkaInt(1, 2);
                std::string wanted = (c == 1) ? "Мягкая мебель" : "Корпусная мебель";
                found = products.find([&wanted](const Product& p) { return p.category() == wanted; });
            } else if (choice == 4) {
                cout << "\n Цена от, руб.: ";
                double lo = Interface::proverkaPrice(0.0, 10000000.0);
                cout << " Цена до, руб.: ";
                double hi = Interface::proverkaPrice(lo, 10000000.0);
                found = products.find([lo, hi](const Product& p) {
                    return p.getRetailPrice() >= lo && p.getRetailPrice() <= hi; });
            } else {
                found = products.find([](const Product& p) { return p.getQuantity() > 0; });
            }

            cout << "\n";
            if (found.empty()) {
                Interface::warning(" По вашему запросу ничего не найдено.");
            } else {
                printProductsTable(found, fullView);
                Interface::success(" Найдено записей: " + std::to_string(found.size()));
            }
            Interface::pressEnter();
        }
    }


    void Logic::addSupplier() {
        Interface::clear();
        Interface::banner("ДОБАВЛЕНИЕ ПОСТАВЩИКА");
        cout << "\n ID поставщика (4 цифры, например 0001): ";
        int id;
        while (true) {
            id = Interface::proverkaID4();
            if (findSupplier(id)) Interface::error(" Ошибка! Поставщик с таким ID уже существует! Введите другой: ");
            else break;
        }
        cout << " Название компании: ";
        std::string name = Interface::getString(30);
        cout << " Город: ";
        std::string city = Interface::getName(false);
        cout << " Телефон (Формат +375XXXXXXXXX): ";
        std::string phone = Interface::getPhone();

        try {
            dm().getSuppliers().add(Supplier(id, name, city, phone));
        } catch (const SalonException& ex) {
            Interface::error(std::string("\n ") + ex.what());
            Interface::pressEnter();
            return;
        }
        persist();
        Interface::success("\n Успех! Поставщик добавлен!");
        Interface::pressEnter();
    }

    void Logic::deleteSupplier() {
        Interface::clear();
        Interface::banner("УДАЛЕНИЕ ПОСТАВЩИКА");
        if (dm().getSuppliers().empty()) {
            Interface::warning("\n Список поставщиков пуст, удалять нечего!");
            Interface::pressEnter();
            return;
        }
        cout << "\n";
        printSuppliersTable(dm().getSuppliers().all());
        cout << "\n Введите ID поставщика для удаления (или 0 для отмены): ";
        int id = Interface::proverkaInt(0, 9999);
        if (id == 0) return;
        auto s = findSupplier(id);
        if (!s) { Interface::error("\n Ошибка! Поставщик не найден."); Interface::pressEnter(); return; }
        int used = productsOfSupplier(id);
        if (used > 0) {
            Interface::error("\n Ошибка! Нельзя удалить: в каталоге " + std::to_string(used) +
                             " товар(ов) этого поставщика. Сначала удалите или измените их.");
            Interface::pressEnter();
            return;
        }
        if (!confirm("Удалить поставщика «" + s->getName() + "»?")) return;
        dm().getSuppliers().removeIf([id](const Supplier& x) { return x.getId() == id; });
        persist();
        Interface::success("\n Успех! Поставщик удалён.");
        Interface::pressEnter();
    }

    void Logic::editSupplier() {
        Interface::clear();
        Interface::banner("РЕДАКТИРОВАНИЕ ПОСТАВЩИКА");
        if (dm().getSuppliers().empty()) {
            Interface::warning("\n Список поставщиков пуст, редактировать нечего!");
            Interface::pressEnter();
            return;
        }
        cout << "\n";
        printSuppliersTable(dm().getSuppliers().all());
        cout << "\n Введите ID поставщика для редактирования (или 0 для отмены): ";
        int id = Interface::proverkaInt(0, 9999);
        if (id == 0) return;
        auto s = findSupplier(id);
        if (!s) { Interface::error("\n Ошибка! Поставщик не найден."); Interface::pressEnter(); return; }

        while (true) {
            Interface::clear();
            Interface::banner("РЕДАКТИРОВАНИЕ ПОСТАВЩИКА");
            cout << "\n";
            printSuppliersTable({ s });
            Interface::setColor(14);
            cout << "\n 1 - Название\n 2 - Город\n 3 - Телефон\n 0 - Назад\n Ваш выбор: ";
            Interface::setColor(7);
            int choice = Interface::proverkaInt(0, 3);
            if (choice == 0) return;
            cout << " Новое значение: ";
            try {
                if (choice == 1) s->setName(Interface::getString(30));
                else if (choice == 2) s->setCity(Interface::getName(false));
                else s->setPhone(Interface::getPhone());
            } catch (const SalonException& ex) {
                Interface::error(std::string("\n ") + ex.what());
                Interface::pressEnter();
                continue;
            }
            persist();
            Interface::success("\n Успех! Данные обновлены.");
            Interface::pressEnter();
        }
    }

    void Logic::showAllSuppliers() {
        Interface::clear();
        Interface::banner("ПОСТАВЩИКИ", 57);
        if (dm().getSuppliers().empty()) {
            Interface::warning("\n Список поставщиков пока пуст.");
            Interface::pressEnter();
            return;
        }
        cout << "\n";
        printSuppliersTable(dm().getSuppliers().all());
        Interface::success(" Всего записей: " + std::to_string(dm().getSuppliers().count()));
        Interface::pressEnter();
    }

    void Logic::buyFurniture(const std::shared_ptr<Employee>& user) {
        bool boughtAnything = false;
        while (true) {
            Interface::clear();
            Interface::banner("ПОКУПКА МЕБЕЛИ", 57);
            cout << "\n Ваш баланс: ";
            Interface::setColor(11);
            cout << Utils::formatNumber(user->getBalance()) << " руб.\n";
            Interface::setColor(7);
            cout << "\n";
            printProductsTable(dm().getProducts().all(), false);

            cout << "\n Введите ID товара для покупки (или 0 для отмены): ";
            int id = Interface::proverkaInt(0, 9999999);
            if (id == 0) return;

            auto product = findProduct(id);
            if (!product) {
                Interface::error("\n Ошибка! Товар не найден.");
            } else if (product->getQuantity() == 0) {
                Interface::error("\n Ошибка! К сожалению, товар закончился на складе!");
            } else {
                cout << " Количество (доступно " << product->getQuantity() << "): ";
                int qty = Interface::proverkaInt(1, product->getQuantity());
                double total = product->getRetailPrice() * qty;

                if (user->getBalance() < total) {
                    Interface::error("\n Ошибка! Недостаточно средств на балансе (нужно " +
                                     Utils::formatNumber(total) + " руб., у вас " +
                                     Utils::formatNumber(user->getBalance()) +
                                     " руб.). Пополните баланс в пункте меню «Пополнить баланс».");
                } else {
                    try {
                        Sale sale(product->getId(), product->getName(), product->category(), qty,
                                  product->getRetailPrice(), product->totalCostPerUnit(), 0.0,
                                  Utils::currentDate(), user->getLogin(), user->fullName());
                        product->reduceStock(qty);
                        user->spend(total);
                        dm().getSales().add(sale);
                        persist();

                        auto receipt = buildReceipt(sale, *user);
                        try {
                            dm().appendReceipt(Interface::boxLines(receipt, 44));
                        } catch (const SalonException& ex) {
                            Interface::error(std::string(" ") + ex.what());
                        }

                        Interface::clear();
                        Interface::banner("ПОКУПКА ОФОРМЛЕНА", 57);
                        cout << "\n";
                        Interface::printBox(receipt, 10, 44);
                        cout << "\n Остаток на балансе: ";
                        Interface::setColor(10);
                        cout << Utils::formatNumber(user->getBalance()) << " руб.\n";
                        Interface::setColor(7);
                        cout << " Чек сохранён в файл receipts.txt\n";
                        boughtAnything = true;
                    } catch (const SalonException& ex) {
                        Interface::error(std::string("\n ") + ex.what());
                    }
                }
            }

            if (boughtAnything) cout << "\n Хотите купить что-то ещё? (1 - Да, 0 - В меню): ";
            else cout << "\n Повторить попытку? (1 - Да, 0 - В меню): ";
            if (Interface::proverkaInt(0, 1) == 0) break;
        }
    }

    void Logic::topUpRequest(const std::shared_ptr<Employee>& user) {
        Interface::clear();
        Interface::banner("ПОПОЛНЕНИЕ БАЛАНСА");
        cout << "\n Текущий баланс: " << Utils::formatNumber(user->getBalance()) << " руб.\n";
        if (user->getPendingBalance() > 0.0) {
            Interface::warning(" У вас уже есть заявка на " + Utils::formatNumber(user->getPendingBalance()) +
                               " руб., ожидающая одобрения администратором.");
            Interface::pressEnter();
            return;
        }
        cout << " Сумма пополнения, руб.: ";
        double amount = Interface::proverkaPrice(1.0, 1000000.0);
        try {
            user->requestTopUp(amount);
        } catch (const SalonException& ex) {
            Interface::error(std::string("\n ") + ex.what());
            Interface::pressEnter();
            return;
        }
        persist();
        Interface::success("\n Успех! Заявка отправлена! Ожидайте подтверждения администратором.");
        Interface::pressEnter();
    }

    void Logic::manageTopUpRequests() {
        while (true) {
            Interface::clear();
            cout << "\033[38;2;222;184;135m*** ЗАЯВКИ НА ПОПОЛНЕНИЕ БАЛАНСА ***\033[0m\n\n";

            auto pending = dm().getEmployees().findFirst(
                [](const Employee& e) { return e.getPendingBalance() > 0.0; });
            if (!pending) {
                cout << " Новых заявок нет.\n";
                Interface::pressEnter();
                return;
            }

            cout << " ----------------------------------\n";
            cout << " Клиент:        "; Interface::setColor(11);
            cout << pending->fullName() << " (" << pending->getLogin() << ")\n"; Interface::setColor(7);
            cout << " Баланс сейчас: " << Utils::formatNumber(pending->getBalance()) << " руб.\n";
            cout << " Запрошено:     +" << Utils::formatNumber(pending->getPendingBalance()) << " руб.\n";
            cout << " ----------------------------------\n\n";
            Interface::setColor(14);
            cout << " 1 - Одобрить пополнение\n 2 - Отказать\n 0 - Прервать и выйти в меню\n";
            cout << " Ваш выбор: ";
            Interface::setColor(7);

            int choice = Interface::proverkaInt(0, 2);
            if (choice == 0) return;

            if (choice == 1) {
                pending->approveTopUp();
                Interface::success("\n Успех! Баланс пополнен!");
            } else {
                pending->declineTopUp();
                Interface::error("\n В пополнении отказано.");
            }
            persist();
            Interface::pressEnter();
        }
    }

    void Logic::showMySales(const std::shared_ptr<Employee>& user) {
        Interface::clear();
        Interface::banner("МОИ ПОКУПКИ", 57);
        auto mine = salesOf(user->getLogin());
        if (mine.empty()) {
            Interface::warning("\n У вас пока нет покупок.");
            Interface::pressEnter();
            return;
        }
        cout << "\n";
        printSalesTable(mine, false);
        Totals t;
        for (const auto& s : mine) t.add(*s);
        printTotalsLine(t);
        Interface::pressEnter();
    }

    void Logic::showSalesJournal() {
        Interface::clear();
        Interface::banner("ЖУРНАЛ ПОКУПОК", 57);
        if (dm().getSales().empty()) {
            Interface::warning("\n Покупок пока не было.");
            Interface::pressEnter();
            return;
        }
        cout << "\n";
        printSalesTable(dm().getSales().all(), true);
        Totals t;
        for (const auto& s : dm().getSales().all()) t.add(*s);
        printTotalsLine(t);
        Interface::pressEnter();
    }

    void Logic::showProfile(const std::shared_ptr<Employee>& user) {
        Interface::clear();
        Totals t;
        for (const auto& s : salesOf(user->getLogin())) t.add(*s);

        std::vector<std::string> lines = {
            "~МОЙ ПРОФИЛЬ",
            "---",
            "Логин:        " + user->getLogin(),
            "ФИО:          " + user->fullName(),
            "Телефон:      " + user->getPhone(),
            "Роль:         " + user->roleName(),
            "Баланс:       " + Utils::formatNumber(user->getBalance()) + " руб."
        };
        if (user->getPendingBalance() > 0.0)
            lines.push_back("Заявка:       +" + Utils::formatNumber(user->getPendingBalance()) + " руб. (ожидает одобрения)");
        lines.push_back("---");
        lines.push_back("Покупок:      " + std::to_string(t.sales));
        lines.push_back("Куплено шт.:  " + std::to_string(t.units));
        lines.push_back("Потрачено:    " + Utils::formatNumber(t.revenue) + " руб.");

        Interface::printBox(lines, 11, 50);
        Interface::pressEnter();
    }

    void Logic::showTop5(bool byProfit) {
        Interface::clear();
        Interface::banner(byProfit ? "ХИТЫ ПРОДАЖ (ПО ПРИБЫЛИ)" : "ХИТЫ ПРОДАЖ (ПО КОЛИЧЕСТВУ)", 57);
        cout << "\n";

        struct Agg { std::string name; int units = 0; double profit = 0.0; };
        std::map<int, Agg> byProduct;
        for (const auto& s : dm().getSales().all()) {
            Agg& a = byProduct[s->getProductId()];
            a.name = s->getProductName();
            a.units += s->getQuantity();
            a.profit += s->profit();
        }
        if (byProduct.empty()) {
            Interface::warning(" Пока не оформлено ни одной продажи!");
            Interface::pressEnter();
            return;
        }

        std::vector<Agg> list;
        for (const auto& kv : byProduct) list.push_back(kv.second);
        std::sort(list.begin(), list.end(), [byProfit](const Agg& a, const Agg& b) {
            return byProfit ? a.profit > b.profit : a.units > b.units; });

        const int MAX_BAR_LENGTH = 30;
        const int colors[5] = { 10, 11, 14, 13, 9 };
        double maxValue = byProfit ? list[0].profit : list[0].units;
        std::size_t limit = std::min<std::size_t>(5, list.size());

        for (std::size_t i = 0; i < limit; ++i) {
            double value = byProfit ? list[i].profit : list[i].units;
            if (value <= 0) continue;
            int bar = maxValue > 0 ? static_cast<int>(std::lround(value / maxValue * MAX_BAR_LENGTH)) : 1;
            bar = Utils::clampValue(bar, 1, MAX_BAR_LENGTH);

            Interface::setColor(colors[i]);
            cout << " " << (i + 1) << ". " << Utils::padUtf8(Utils::truncateUtf8(list[i].name, 28), 29);
            for (int b = 0; b < bar; ++b) cout << "█";
            cout << " " << (byProfit ? Utils::formatNumber(list[i].profit) + " руб." : std::to_string(list[i].units) + " шт.");
            cout << "\n";
            Interface::setColor(7);
        }
        Interface::pressEnter();
    }

    // Logic::reportForPeriod
    void Logic::reportForPeriod() {
        Interface::clear();
        Interface::banner("ОТЧЁТ ПО ПРИБЫЛИ ЗА ПЕРИОД", 57);
        cout << "\n Начало периода (дд.мм.гггг): ";
        std::string from = Interface::proverkaDate();
        cout << " Конец периода (дд.мм.гггг): ";
        std::string to;
        while (true) {
            to = Interface::proverkaDate();
            if (Utils::dateKey(to) < Utils::dateKey(from)) Interface::error(" Ошибка! Конец периода раньше начала: ");
            else break;
        }
        int fromKey = Utils::dateKey(from), toKey = Utils::dateKey(to);

        auto inPeriod = dm().getSales().find([fromKey, toKey](const Sale& s) {
            int k = Utils::dateKey(s.getDate());
            return k >= fromKey && k <= toKey; });

        Interface::clear();
        Interface::banner("ОТЧЁТ ПО ПРИБЫЛИ ЗА ПЕРИОД", 57);
        if (inPeriod.empty()) {
            Interface::warning("\n За выбранный период продаж не было.");
            Interface::pressEnter();
            return;
        }

        Totals all;
        std::map<std::string, Totals> byCategory;
        for (const auto& s : inPeriod) { all.add(*s); byCategory[s->getCategory()].add(*s); }
        double margin = all.revenue > 0 ? all.profit / all.revenue * 100.0 : 0.0;
        double avgCheck = all.sales > 0 ? all.revenue / all.sales : 0.0;

        std::vector<std::string> summary = {
            "~ИТОГИ ЗА ПЕРИОД",
            "---",
            "Период:            " + from + " - " + to,
            "Количество продаж: " + std::to_string(all.sales),
            "Продано единиц:    " + std::to_string(all.units),
            "Выручка:           " + Utils::formatNumber(all.revenue) + " руб.",
            "Себестоимость:     " + Utils::formatNumber(all.cost) + " руб.",
            "ПРИБЫЛЬ:           " + Utils::formatNumber(all.profit) + " руб.",
            "Рентабельность:    " + Utils::formatNumber(margin) + " %",
            "Средний чек:       " + Utils::formatNumber(avgCheck) + " руб."
        };
        cout << "\n";
        Interface::printBox(summary, all.profit < 0 ? 12 : 11, 50);

        std::vector<std::vector<Cell>> rows;
        std::vector<std::string> fileLines = Interface::boxLines(summary, 50);
        fileLines.push_back("");
        fileLines.push_back("Прибыль по категориям:");
        for (const auto& kv : byCategory) {
            rows.push_back({ Cell(kv.first), Cell(std::to_string(kv.second.sales)), Cell(std::to_string(kv.second.units)),
                             Cell(Utils::formatNumber(kv.second.revenue)), Cell(Utils::formatNumber(kv.second.cost)),
                             Cell(Utils::formatNumber(kv.second.profit), kv.second.profit < 0 ? 12 : 10) });
            fileLines.push_back("  " + kv.first + ": продаж " + std::to_string(kv.second.sales) +
                                ", выручка " + Utils::formatNumber(kv.second.revenue) +
                                ", прибыль " + Utils::formatNumber(kv.second.profit));
        }
        cout << "\n";
        Interface::printTable({ "Категория", "Продаж", "Единиц", "Выручка", "Себестоимость", "Прибыль" },
                              { 20, 9, 9, 13, 15, 13 }, rows);

        cout << "\n";
        if (confirm("Сохранить отчёт в файл report.txt?")) {
            try {
                DataManager::writeTextFile("report.txt", fileLines);
                Interface::success(" Отчёт сохранён в файл report.txt");
            } catch (const SalonException& ex) {
                Interface::error(std::string(" ") + ex.what());
            }
        }
        Interface::pressEnter();
    }

    void Logic::reportByMonths() {
        Interface::clear();
        Interface::banner("ПРИБЫЛЬ ПО МЕСЯЦАМ ГОДА", 57);
        cout << "\n Введите год (например 2026): ";
        int year = Interface::proverkaInt(2020, 2100);

        ProfitReport report("Прибыль за " + std::to_string(year) + " год");
        for (const auto& s : dm().getSales().all()) {
            int key = Utils::dateKey(s->getDate());
            if (key / 10000 != year) continue;
            int month = (key / 100) % 100 - 1;
            report.addSale(month, s->revenue(), s->profit());
        }

        Interface::clear();
        Interface::banner("ПРИБЫЛЬ ПО МЕСЯЦАМ ГОДА", 57);
        if (report.totalSales() == 0) {
            Interface::warning("\n В " + std::to_string(year) + " году продаж не было.");
            Interface::pressEnter();
            return;
        }

        static const char* names[12] = { "Январь", "Февраль", "Март", "Апрель", "Май", "Июнь",
                                         "Июль", "Август", "Сентябрь", "Октябрь", "Ноябрь", "Декабрь" };
        double maxProfit = 0.0;
        for (int i = 0; i < report.size(); ++i) maxProfit = std::max(maxProfit, report.profitAt(i));

        std::vector<std::vector<Cell>> rows;
        for (int i = 0; i < report.size(); ++i) {
            std::string bar;
            if (report.profitAt(i) > 0 && maxProfit > 0) {
                int len = static_cast<int>(std::lround(report.profitAt(i) / maxProfit * 20.0));
                len = Utils::clampValue(len, 1, 20);
                for (int b = 0; b < len; ++b) bar += "█";
            }
            rows.push_back({ Cell(names[i]), Cell(std::to_string(report.salesAt(i))),
                             Cell(Utils::formatNumber(report.revenueAt(i))),
                             Cell(Utils::formatNumber(report.profitAt(i)), report.profitAt(i) < 0 ? 12 : 10),
                             Cell(bar, 10) });
        }
        cout << "\n";
        Interface::printTable({ "Месяц", "Продаж", "Выручка", "Прибыль", "График" },
                              { 13, 9, 14, 14, 24 }, rows);
        cout << "\n " << report << "\n";
        Interface::success(" Лучший месяц: " + std::string(names[report.bestPeriod()]) + " (прибыль " +
                           Utils::formatNumber(report.profitAt(report.bestPeriod())) + " руб.)");
        Interface::pressEnter();
    }

    void Logic::reportBySellers() {
        Interface::clear();
        Interface::banner("ПОКУПКИ ПО КЛИЕНТАМ", 57);
        if (dm().getSales().empty()) {
            Interface::warning("\n Покупок пока не было.");
            Interface::pressEnter();
            return;
        }
        std::map<std::string, Totals> bySeller;
        for (const auto& s : dm().getSales().all()) bySeller[s->getSeller()].add(*s);

        std::vector<std::pair<std::string, Totals>> list(bySeller.begin(), bySeller.end());
        std::sort(list.begin(), list.end(), [](const auto& a, const auto& b) { return a.second.profit > b.second.profit; });

        std::vector<std::vector<Cell>> rows;
        Totals grand;
        for (const auto& kv : list) {
            rows.push_back({ Cell(sellerDisplay(kv.first)), Cell(kv.first), Cell(std::to_string(kv.second.sales)),
                             Cell(std::to_string(kv.second.units)), Cell(Utils::formatNumber(kv.second.revenue)),
                             Cell(Utils::formatNumber(kv.second.profit), kv.second.profit < 0 ? 12 : 10) });
            grand.sales += kv.second.sales; grand.units += kv.second.units;
            grand.revenue += kv.second.revenue; grand.profit += kv.second.profit;
        }
        cout << "\n";
        Interface::printTable({ "Клиент", "Логин", "Покупок", "Единиц", "Потрачено", "Прибыль салона" },
                              { 30, 18, 10, 9, 14, 17 }, rows);
        printTotalsLine(grand);
        Interface::pressEnter();
    }

} 
