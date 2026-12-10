#pragma once
#include <memory>
#include "Employee.h"

namespace FurnitureSalon {

    class Logic {
    public:
        static bool startup();
        static void shutdown();

        static void registerUser();
        static std::shared_ptr<Employee> loginUser();
        static void manageRegistrations();
        static void manageTopUpRequests();
        static void editUserLogin();
        static void showEmployees();
        static void deleteEmployee(const std::shared_ptr<Employee>& current);

        static void addProduct();
        static void showCatalog(bool fullView);
        static void deleteProduct();
        static void editProduct();
        static void sortProducts();
        static void searchProducts(bool fullView);
        static int getProductsCount();

        static void addSupplier();
        static void deleteSupplier();
        static void editSupplier();
        static void showAllSuppliers();

        static void buyFurniture(const std::shared_ptr<Employee>& user);
        static void topUpRequest(const std::shared_ptr<Employee>& user);
        static void showMySales(const std::shared_ptr<Employee>& user);
        static void showSalesJournal();
        static void showProfile(const std::shared_ptr<Employee>& user);
        static void showTop5(bool byProfit);
        static void reportForPeriod();
        static void reportByMonths();
        static void reportBySellers();
    };

} 
