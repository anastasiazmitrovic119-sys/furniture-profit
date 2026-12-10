#pragma once
#include "Repository.h"
#include "Product.h"
#include "Supplier.h"
#include "Employee.h"
#include "Sale.h"
#include <memory>
#include <string>
#include <vector>

namespace FurnitureSalon {

    class DataManager {
        Repository<Product> products;
        Repository<Supplier> suppliers;
        Repository<Employee> employees;
        Repository<Sale> sales;

        static std::unique_ptr<DataManager> instance;
        DataManager() = default;

        static const std::string PRODUCTS_FILE;
        static const std::string SUPPLIERS_FILE;
        static const std::string USERS_FILE;
        static const std::string SALES_FILE;
        static const std::string RECEIPTS_FILE;

        void seedDefaultAdmin();

    public:
        DataManager(const DataManager&) = delete;
        DataManager& operator=(const DataManager&) = delete;

        static DataManager& getInstance();

        Repository<Product>& getProducts() { return products; }
        Repository<Supplier>& getSuppliers() { return suppliers; }
        Repository<Employee>& getEmployees() { return employees; }
        Repository<Sale>& getSales() { return sales; }

        void loadAll();
        void saveAll() const;

        void appendReceipt(const std::vector<std::string>& lines) const;
       
        static void writeTextFile(const std::string& fileName, const std::vector<std::string>& lines);
    };

} 
