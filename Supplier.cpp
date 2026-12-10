#include "Supplier.h"
#include "Exceptions.h"
#include "Utils.h"

namespace FurnitureSalon {

    Supplier::Supplier() : id(0) {}

    Supplier::Supplier(int id, std::string name, std::string city, std::string phone)
        : id(id), name(std::move(name)), city(std::move(city)), phone(std::move(phone)) {
        if (this->id <= 0) throw ValidationException("ID поставщика должен быть положительным");
        if (this->name.empty()) throw ValidationException("название поставщика не может быть пустым");
    }

    void Supplier::setName(const std::string& newName) {
        if (newName.empty()) throw ValidationException("название поставщика не может быть пустым");
        name = newName;
    }

    void Supplier::setCity(const std::string& newCity) { city = newCity; }
    void Supplier::setPhone(const std::string& newPhone) { phone = newPhone; }

    std::ostream& operator<<(std::ostream& out, const Supplier& s) {
        out << s.id << ';' << s.name << ';' << s.city << ';' << s.phone;
        return out;
    }

    std::istream& operator>>(std::istream& in, Supplier& s) {
        std::string line;
        if (!std::getline(in, line)) return in;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) { in.setstate(std::ios::failbit); return in; }
        auto parts = Utils::split(line, ';');
        if (parts.size() != 4) throw FileException("неверная строка в файле поставщиков");
        try {
            s.id = std::stoi(parts[0]);
        } catch (const std::exception&) {
            throw FileException("неверный ID поставщика в файле");
        }
        s.name = parts[1];
        s.city = parts[2];
        s.phone = parts[3];
        return in;
    }

} 
