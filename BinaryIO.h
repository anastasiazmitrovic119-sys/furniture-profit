#pragma once
#include <istream>
#include <ostream>
#include <string>
#include <cstdint>
#include "Exceptions.h"

namespace FurnitureSalon {

    namespace BinaryIO {

        template <typename T>
        void writeValue(std::ostream& out, const T& value) {
            out.write(reinterpret_cast<const char*>(&value), sizeof(T));
            if (!out) throw FileException("ошибка записи в двоичный файл");
        }

        template <typename T>
        T readValue(std::istream& in) {
            T value{};
            in.read(reinterpret_cast<char*>(&value), sizeof(T));
            if (!in) throw FileException("двоичный файл данных повреждён");
            return value;
        }

        inline void writeString(std::ostream& out, const std::string& s) {
            std::uint32_t len = static_cast<std::uint32_t>(s.size());
            writeValue(out, len);
            out.write(s.data(), static_cast<std::streamsize>(len));
            if (!out) throw FileException("ошибка записи строки в двоичный файл");
        }

        inline std::string readString(std::istream& in) {
            std::uint32_t len = readValue<std::uint32_t>(in);
            if (len > 1000000u) throw FileException("двоичный файл данных повреждён (длина строки)");
            std::string s(len, '\0');
            if (len > 0) in.read(&s[0], static_cast<std::streamsize>(len));
            if (!in) throw FileException("двоичный файл данных повреждён (строка)");
            return s;
        }

    } 
} 
