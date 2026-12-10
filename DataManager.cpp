#include "DataManager.h"
#include "ProductFactory.h"
#include "Utils.h"
#include "Exceptions.h"
#include <fstream>
#include <algorithm>

namespace FurnitureSalon {

    std::unique_ptr<DataManager> DataManager::instance = nullptr;

    const std::string DataManager::PRODUCTS_FILE = "products.bin";
    const std::string DataManager::SUPPLIERS_FILE = "suppliers.txt";
    const std::string DataManager::USERS_FILE = "users.txt";
    const std::string DataManager::SALES_FILE = "sales.txt";
    const std::string DataManager::RECEIPTS_FILE = "receipts.txt";

    DataManager& DataManager::getInstance() {
        if (!instance) instance.reset(new DataManager());
        return *instance;
    }

    void DataManager::seedDefaultAdmin() {
        employees.add(std::make_shared<Administrator>(
            "admin", Utils::PasswordHasher::hash("11111111"), "+375290000000",
            "Администратор", "Системы", "-", true));
    }

    void DataManager::loadAll() {
        products.clear();
        suppliers.clear();
        employees.clear();
        sales.clear();

        {   
            std::ifstream in(PRODUCTS_FILE, std::ios::binary);
            if (in.is_open()) {
                while (true) {
                    std::unique_ptr<Product> p = ProductFactory::readFromBinary(in);
                    if (!p) break;
                    products.add(std::shared_ptr<Product>(std::move(p)));
                }
            }
        }
        {   
            std::ifstream in(SUPPLIERS_FILE);
            if (in.is_open()) {
                Supplier s;
                while (in >> s) suppliers.add(s);
            }
        }
        {   
            std::ifstream in(USERS_FILE);
            if (in.is_open()) {
                std::string line;
                while (std::getline(in, line)) {
                    if (line.empty()) continue;
                    employees.add(Employee::parse(line));
                }
            }
        }
        {   
            std::ifstream in(SALES_FILE);
            if (in.is_open()) {
                Sale s;
                int maxId = 0;
                while (in >> s) {
                    sales.add(s);
                    maxId = std::max(maxId, s.getId());
                }
                Sale::resetIdCounter(maxId + 1);
            }
        }

        bool hasAdmin = !employees.find([](const Employee& e) { return e.getLogin() == "admin"; }).empty();
        if (!hasAdmin) {
            seedDefaultAdmin();
            saveAll();
        }
    }

    void DataManager::saveAll() const {
        {
            std::ofstream out(PRODUCTS_FILE, std::ios::binary | std::ios::trunc);
            if (!out.is_open()) throw FileException("не удалось открыть " + PRODUCTS_FILE + " для записи");
            for (const auto& p : products.all()) p->writeBinary(out);
            if (!out) throw FileException("ошибка записи в " + PRODUCTS_FILE);
        }
        {
            std::ofstream out(SUPPLIERS_FILE, std::ios::trunc);
            if (!out.is_open()) throw FileException("не удалось открыть " + SUPPLIERS_FILE + " для записи");
            for (const auto& s : suppliers.all()) out << *s << '\n';
            if (!out) throw FileException("ошибка записи в " + SUPPLIERS_FILE);
        }
        {
            std::ofstream out(USERS_FILE, std::ios::trunc);
            if (!out.is_open()) throw FileException("не удалось открыть " + USERS_FILE + " для записи");
            for (const auto& e : employees.all()) out << *e << '\n';
            if (!out) throw FileException("ошибка записи в " + USERS_FILE);
        }
        {
            std::ofstream out(SALES_FILE, std::ios::trunc);
            if (!out.is_open()) throw FileException("не удалось открыть " + SALES_FILE + " для записи");
            for (const auto& s : sales.all()) out << *s << '\n';
            if (!out) throw FileException("ошибка записи в " + SALES_FILE);
        }
    }

    void DataManager::appendReceipt(const std::vector<std::string>& lines) const {
        std::ofstream out(RECEIPTS_FILE, std::ios::app);
        if (!out.is_open()) throw FileException("не удалось открыть " + RECEIPTS_FILE + " для записи");
        for (const auto& l : lines) out << l << '\n';
        out << '\n';
        if (!out) throw FileException("ошибка записи в " + RECEIPTS_FILE);
    }

    void DataManager::writeTextFile(const std::string& fileName, const std::vector<std::string>& lines) {
        std::ofstream out(fileName, std::ios::trunc);
        if (!out.is_open()) throw FileException("не удалось открыть " + fileName + " для записи");
        for (const auto& l : lines) out << l << '\n';
        if (!out) throw FileException("ошибка записи в " + fileName);
    }

} 
