#pragma once
#include <string>
#include <iostream>

namespace FurnitureSalon {

    class Sale {
        int id;
        int productId;
        std::string productName;
        std::string category;
        int quantity;
        double unitPrice;        // розничная цена за единицу на момент продажи
        double unitCost;         // закупка + доп. затраты за единицу на момент продажи
        double discountPercent;
        std::string date;        // дд.мм.гггг
        std::string sellerLogin;
        std::string customer;    // имя покупателя ("-" если не указано)

        static int nextId;       // статическое поле: сквозной счётчик номеров продаж

    public:
        Sale();
        Sale(int productId, std::string productName, std::string category, int quantity,
             double unitPrice, double unitCost, double discountPercent,
             std::string date, std::string sellerLogin, std::string customer);

        static void resetIdCounter(int startFrom);   // статические методы
        static int peekNextId() { return nextId; }

        double revenue() const;    // выручка с учётом скидки
        double cost() const;       // полная себестоимость продажи
        double profit() const;     // прибыль = выручка - себестоимость

        int getId() const { return id; }
        int getProductId() const { return productId; }
        const std::string& getProductName() const { return productName; }
        const std::string& getCategory() const { return category; }
        int getQuantity() const { return quantity; }
        double getUnitPrice() const { return unitPrice; }
        double getDiscountPercent() const { return discountPercent; }
        const std::string& getDate() const { return date; }
        const std::string& getSeller() const { return sellerLogin; }
        const std::string& getCustomer() const { return customer; }
        void setSeller(const std::string& login) { sellerLogin = login; }

        bool operator<(const Sale& other) const;    // сравнение по прибыли
        bool operator==(const Sale& other) const { return id == other.id; }

        friend std::ostream& operator<<(std::ostream& out, const Sale& s);
        friend std::istream& operator>>(std::istream& in, Sale& s);
        friend double operator+(const Sale& a, const Sale& b);  // суммарная выручка двух продаж
    };

} 