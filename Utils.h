#pragma once
#include <string>
#include <vector>

namespace FurnitureSalon {

    namespace Utils {

        class PasswordHasher {
        public:
            static std::string hash(const std::string& password);
        private:
            PasswordHasher() = default;
        };

        template <typename T>
        T clampValue(T value, T minV, T maxV) {
            if (value < minV) return minV;
            if (value > maxV) return maxV;
            return value;
        }

        std::size_t utf8Length(const std::string& s);
        std::string padUtf8(const std::string& s, std::size_t width);
        std::string padUtf8Left(const std::string& s, std::size_t width);
        std::string padCenter(const std::string& s, std::size_t width);
        std::string truncateUtf8(const std::string& s, std::size_t maxLen);
        std::string toLowerUtf8(const std::string& s);

        std::string currentDate();                       // дд.мм.гггг
        bool isValidDate(int d, int m, int y);
        int dateKey(const std::string& ddmmyyyy);        // ггггммдд (0 если формат неверный)
        std::string formatNumber(double value);           // 33750 или 33750.5 (без хвостовых нулей)
        std::string zeroPad(int value, int width);        // 0000012
        std::vector<std::string> split(const std::string& s, char delimiter);

        int readKey();

    }
} 
