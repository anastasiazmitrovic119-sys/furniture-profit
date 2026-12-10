#pragma once
#include <string>
#include <iostream>
#include <memory>

namespace FurnitureSalon {

    enum class Role { Client, Administrator };

    class Employee {
    protected:
        std::string login;
        std::string passwordHash;   
        std::string phone;
        std::string lastName;
        std::string firstName;
        std::string patronymic;
        bool approved;              
        double balance;            
        double pendingBalance;      

    public:
        Employee(std::string login, std::string passwordHash, std::string phone,
                 std::string lastName, std::string firstName, std::string patronymic,
                 bool approved);
        virtual ~Employee() = default;

        virtual Role role() const = 0;
        virtual std::string roleName() const = 0;
        virtual std::string roleCode() const = 0;   

        const std::string& getLogin() const { return login; }
        const std::string& getPasswordHash() const { return passwordHash; }
        const std::string& getPhone() const { return phone; }
        const std::string& getLastName() const { return lastName; }
        const std::string& getFirstName() const { return firstName; }
        const std::string& getPatronymic() const { return patronymic; }
        std::string fullName() const;
        bool isApproved() const { return approved; }
        double getBalance() const { return balance; }
        double getPendingBalance() const { return pendingBalance; }

        void setLogin(const std::string& newLogin);
        void approve() { approved = true; }
        bool checkPassword(const std::string& hashedAttempt) const { return passwordHash == hashedAttempt; }

        void setBalance(double value);           // восстановление из файла / служебное начисление
        void setPendingBalance(double value);     // восстановление из файла
        void requestTopUp(double amount);         // клиент подаёт заявку на пополнение баланса
        void approveTopUp();                      // администратор одобряет: balance += pendingBalance
        void declineTopUp();                      // администратор отклоняет: pendingBalance = 0
        void spend(double amount);                // списание при покупке (с проверкой достаточности средств)

        static std::shared_ptr<Employee> parse(const std::string& line);

        friend std::ostream& operator<<(std::ostream& out, const Employee& e);
    };

    class Client : public Employee {
    public:
        Client(std::string login, std::string passwordHash, std::string phone,
               std::string lastName, std::string firstName, std::string patronymic,
               bool approved = false);
        Role role() const override { return Role::Client; }
        std::string roleName() const override { return "Клиент"; }
        std::string roleCode() const override { return "CLIENT"; }
    };

    class Administrator : public Employee {
    public:
        Administrator(std::string login, std::string passwordHash, std::string phone,
                      std::string lastName, std::string firstName, std::string patronymic,
                      bool approved = true);
        Role role() const override { return Role::Administrator; }
        std::string roleName() const override { return "Администратор"; }
        std::string roleCode() const override { return "ADMIN"; }
    };

} 
