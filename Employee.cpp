#include "Employee.h"
#include "Exceptions.h"
#include "Utils.h"

namespace FurnitureSalon {

    Employee::Employee(std::string login, std::string passwordHash, std::string phone,
                       std::string lastName, std::string firstName, std::string patronymic,
                       bool approved)
        : login(std::move(login)), passwordHash(std::move(passwordHash)), phone(std::move(phone)),
          lastName(std::move(lastName)), firstName(std::move(firstName)),
          patronymic(std::move(patronymic)), approved(approved), balance(0.0), pendingBalance(0.0) {
        if (this->login.empty()) throw ValidationException("логин не может быть пустым");
    }

    std::string Employee::fullName() const {
        std::string result = lastName + " " + firstName;
        if (!patronymic.empty() && patronymic != "-") result += " " + patronymic;
        return result;
    }

    void Employee::setLogin(const std::string& newLogin) {
        if (newLogin.empty()) throw ValidationException("логин не может быть пустым");
        login = newLogin;
    }

    void Employee::setBalance(double value) {
        if (value < 0.0) throw ValidationException("баланс не может быть отрицательным");
        balance = value;
    }

    void Employee::setPendingBalance(double value) {
        if (value < 0.0) throw ValidationException("сумма заявки не может быть отрицательной");
        pendingBalance = value;
    }

    void Employee::requestTopUp(double amount) {
        if (amount <= 0.0) throw ValidationException("сумма пополнения должна быть больше нуля");
        pendingBalance = amount;
    }

    void Employee::approveTopUp() {
        balance += pendingBalance;
        pendingBalance = 0.0;
    }

    void Employee::declineTopUp() {
        pendingBalance = 0.0;
    }

    void Employee::spend(double amount) {
        if (amount <= 0.0) throw ValidationException("сумма списания должна быть больше нуля");
        if (amount > balance) throw ValidationException("недостаточно средств на балансе");
        balance -= amount;
    }

    std::shared_ptr<Employee> Employee::parse(const std::string& rawLine) {
        std::string line = rawLine;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        auto p = Utils::split(line, ';');
        if (p.size() != 10) throw FileException("неверная строка в файле пользователей");
        bool approvedFlag = (p[7] == "1");

        std::shared_ptr<Employee> e;
        if (p[6] == "ADMIN") e = std::make_shared<Administrator>(p[0], p[1], p[2], p[3], p[4], p[5], approvedFlag);
        else e = std::make_shared<Client>(p[0], p[1], p[2], p[3], p[4], p[5], approvedFlag);

        try {
            e->setBalance(std::stod(p[8]));
            e->setPendingBalance(std::stod(p[9]));
        } catch (const std::exception&) {
            throw FileException("повреждены числовые поля баланса в файле пользователей");
        }
        return e;
    }

    std::ostream& operator<<(std::ostream& out, const Employee& e) {
        out << e.login << ';' << e.passwordHash << ';' << e.phone << ';' << e.lastName << ';'
            << e.firstName << ';' << e.patronymic << ';' << e.roleCode() << ';'
            << (e.approved ? 1 : 0) << ';' << e.balance << ';' << e.pendingBalance;
        return out;
    }

    Client::Client(std::string login, std::string passwordHash, std::string phone,
                   std::string lastName, std::string firstName, std::string patronymic,
                   bool approved)
        : Employee(std::move(login), std::move(passwordHash), std::move(phone), std::move(lastName),
                   std::move(firstName), std::move(patronymic), approved) {}

    Administrator::Administrator(std::string login, std::string passwordHash, std::string phone,
                                 std::string lastName, std::string firstName, std::string patronymic,
                                 bool approved)
        : Employee(std::move(login), std::move(passwordHash), std::move(phone), std::move(lastName),
                   std::move(firstName), std::move(patronymic), approved) {}

} 
