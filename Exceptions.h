#pragma once
#include <exception>
#include <string>

namespace FurnitureSalon {

    class SalonException : public std::exception {
    protected:
        std::string message;
    public:
        explicit SalonException(std::string msg) : message(std::move(msg)) {}
        const char* what() const noexcept override { return message.c_str(); }
    };

    // Ошибка проверки введённых пользователем данных
    class ValidationException : public SalonException {
    public:
        explicit ValidationException(const std::string& msg)
            : SalonException("Ошибка валидации: " + msg) {}
    };

    // Ошибка авторизации / аутентификации
    class AuthException : public SalonException {
    public:
        explicit AuthException(const std::string& msg)
            : SalonException("Ошибка авторизации: " + msg) {}
    };

    // Объект (товар, продавец, продажа) не найден
    class NotFoundException : public SalonException {
    public:
        explicit NotFoundException(const std::string& msg)
            : SalonException("Не найдено: " + msg) {}
    };

    // Ошибка работы с файлами данных
    class FileException : public SalonException {
    public:
        explicit FileException(const std::string& msg)
            : SalonException("Ошибка файла: " + msg) {}
    };

} 