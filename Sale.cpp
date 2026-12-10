#include "Sale.h"
#include "Exceptions.h"
#include "Utils.h"
#include <sstream>
#include <iomanip>

namespace FurnitureSalon {

    int Sale::nextId = 1;

    Sale::Sale()
        : id(0), productId(0), quantity(0), unitPrice(0.0), unitCost(0.0), discountPercent(0.0) {}

    Sale::Sale(int productId, std::string productName, std::string category, int quantity,
               double unitPrice, double unitCost, double discountPercent,
               std::string date, std::string sellerLogin, std::string customer)
        : id(nextId++), productId(productId), productName(std::move(productName)),
          category(std::move(category)), quantity(quantity), unitPrice(unitPrice),
          unitCost(unitCost), discountPercent(discountPercent), date(std::move(date)),
          sellerLogin(std::move(sellerLogin)), customer(std::move(customer)) {
        if (this->quantity <= 0) throw ValidationException("количество в продаже должно быть положительным");
        if (this->unitPrice <= 0.0) throw ValidationException("цена продажи должна быть больше нуля");
        if (this->discountPercent < 0.0 || this->discountPercent > 100.0)
            throw ValidationException("скидка должна быть в диапазоне 0..100%");
    }

    void Sale::resetIdCounter(int startFrom) { nextId = startFrom; }

    double Sale::revenue() const { return unitPrice * quantity * (1.0 - discountPercent / 100.0); }
    double Sale::cost() const { return unitCost * quantity; }
    double Sale::profit() const { return revenue() - cost(); }

    bool Sale::operator<(const Sale& other) const { return profit() < other.profit(); }

    std::ostream& operator<<(std::ostream& out, const Sale& s) {
        std::ostringstream tmp;
        tmp << s.id << ';' << s.productId << ';' << s.productName << ';' << s.category << ';'
            << s.quantity << ';' << std::fixed << std::setprecision(2) << s.unitPrice << ';'
            << s.unitCost << ';' << s.discountPercent << ';' << s.date << ';'
            << s.sellerLogin << ';' << s.customer;
        out << tmp.str();
        return out;
    }

    std::istream& operator>>(std::istream& in, Sale& s) {
        std::string line;
        if (!std::getline(in, line)) return in;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) { in.setstate(std::ios::failbit); return in; }
        auto p = Utils::split(line, ';');
        if (p.size() != 11) throw FileException("неверная строка в файле продаж");
        try {
            s.id = std::stoi(p[0]);
            s.productId = std::stoi(p[1]);
            s.productName = p[2];
            s.category = p[3];
            s.quantity = std::stoi(p[4]);
            s.unitPrice = std::stod(p[5]);
            s.unitCost = std::stod(p[6]);
            s.discountPercent = std::stod(p[7]);
            s.date = p[8];
            s.sellerLogin = p[9];
            s.customer = p[10];
        } catch (const std::exception&) {
            throw FileException("повреждены числовые поля в файле продаж");
        }
        return in;
    }

    double operator+(const Sale& a, const Sale& b) { return a.revenue() + b.revenue(); }

} 
