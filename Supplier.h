#pragma once
#include <string>
#include <iostream>

namespace FurnitureSalon {

    class Supplier {
        int id;                 
        std::string name;
        std::string city;
        std::string phone;

    public:
        Supplier();
        Supplier(int id, std::string name, std::string city, std::string phone);

        int getId() const { return id; }
        const std::string& getName() const { return name; }
        const std::string& getCity() const { return city; }
        const std::string& getPhone() const { return phone; }

        void setName(const std::string& newName);
        void setCity(const std::string& newCity);
        void setPhone(const std::string& newPhone);

        bool operator==(const Supplier& other) const { return id == other.id; }

        friend std::ostream& operator<<(std::ostream& out, const Supplier& s);
        friend std::istream& operator>>(std::istream& in, Supplier& s);
    };

} 
