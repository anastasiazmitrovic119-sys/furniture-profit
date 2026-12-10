#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#endif

#include <iostream>
#include <memory>
#include "Interface.h"
#include "Logic.h"
#include "Employee.h"
#include "Exceptions.h"

using namespace FurnitureSalon;

namespace {

    void emptyCatalogMessage(const std::string& text) {
        Interface::warning("\n " + text);
        Interface::pressEnter();
    }

    void runAdminMenu(const std::shared_ptr<Employee>& user) {
        while (true) {
            int category = Interface::adminPanel();
            if (category == 0) return; // выход из аккаунта

            if (category == 1) {
                while (true) {
                    int action = Interface::productsMenu();
                    if (action == 0) break;
                    if (action == 1) Logic::addProduct();
                    else if (action == 2) Logic::showCatalog(true);
                    else if (action == 3) {
                        if (Logic::getProductsCount() == 0) emptyCatalogMessage("Каталог пуст, удалять нечего!");
                        else Logic::deleteProduct();
                    } else if (action == 4) {
                        if (Logic::getProductsCount() == 0) emptyCatalogMessage("Каталог пуст, редактировать нечего!");
                        else Logic::editProduct();
                    } else if (action == 5) {
                        if (Logic::getProductsCount() == 0) emptyCatalogMessage("Каталог пуст, сортировать нечего!");
                        else Logic::sortProducts();
                    } else if (action == 6) {
                        if (Logic::getProductsCount() == 0) emptyCatalogMessage("Каталог пуст, искать нечего!");
                        else Logic::searchProducts(true);
                    }
                }
            } else if (category == 2) {
                while (true) {
                    int action = Interface::suppliersMenu();
                    if (action == 0) break;
                    if (action == 1) Logic::addSupplier();
                    else if (action == 2) Logic::deleteSupplier();
                    else if (action == 3) Logic::editSupplier();
                    else if (action == 4) Logic::showAllSuppliers();
                }
            } else if (category == 3) {
                while (true) {
                    int action = Interface::usersManagementMenu();
                    if (action == 0) break;
                    if (action == 1) Logic::manageRegistrations();
                    else if (action == 2) Logic::manageTopUpRequests();
                    else if (action == 3) Logic::editUserLogin();
                    else if (action == 4) { Logic::showEmployees(); Interface::pressEnter(); }
                    else if (action == 5) Logic::deleteEmployee(user);
                }
            } else if (category == 4) {
                while (true) {
                    int action = Interface::salesMenu();
                    if (action == 0) break;
                    if (action == 1) Logic::showSalesJournal();
                    else if (action == 2) {
                        while (true) {
                            int sub = Interface::reportsMenu();
                            if (sub == 0) break;
                            if (sub == 1) Logic::reportForPeriod();
                            else if (sub == 2) Logic::reportByMonths();
                            else if (sub == 3) Logic::reportBySellers();
                        }
                    } else if (action == 3) Logic::showTop5(true);
                }
            }
        }
    }

    void handleSellerAction(int action, const std::shared_ptr<Employee>& user) {
        switch (action) {
        case 1: Logic::showCatalog(false); break;
        case 2:
            if (Logic::getProductsCount() == 0) { emptyCatalogMessage("Каталог пуст! Приходите позже."); break; }
            Logic::buyFurniture(user); break;
        case 3: Logic::topUpRequest(user); break;
        case 4: Logic::showMySales(user); break;
        case 5:
            if (Logic::getProductsCount() == 0) { emptyCatalogMessage("Каталог пуст, искать нечего!"); break; }
            Logic::searchProducts(false); break;
        case 6: Logic::showTop5(false); break;
        case 7: Logic::showProfile(user); break;
        default: break;
        }
    }

} 

int main() {
#if defined(_WIN32)
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);
#endif
    Interface::enableANSI();
    Interface::loading();

    try {
        if (!Logic::startup()) return 1;

        std::shared_ptr<Employee> currentUser;

        while (true) {
            if (!currentUser) {
                int choice = Interface::mainMenu();
                if (choice == 0) break;
                if (choice == 1) currentUser = Logic::loginUser();
                if (choice == 2) Logic::registerUser();
            } else {
                bool isAdmin = (currentUser->role() == Role::Administrator);
                if (isAdmin) {
                    runAdminMenu(currentUser);
                    currentUser = nullptr;
                } else {
                    int action = Interface::sellerPanel();
                    if (action == 0) { currentUser = nullptr; continue; }
                    handleSellerAction(action, currentUser);
                }
            }
        }
        Logic::shutdown();
    } catch (const SalonException& ex) {
        std::cerr << "\nКритическая ошибка приложения: " << ex.what() << std::endl;
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "\nНепредвиденная ошибка: " << ex.what() << std::endl;
        return 1;
    }
    return 0;
}
