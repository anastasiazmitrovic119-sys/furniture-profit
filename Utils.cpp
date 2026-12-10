#include "Utils.h"
#include <sstream>
#include <iomanip>
#include <iostream>
#include <ctime>
#include <cstdlib>
#include <cstdint>
#include <cctype>

#if defined(_WIN32)
    #include <conio.h>
#else
    #include <termios.h>
    #include <unistd.h>
#endif

namespace FurnitureSalon {
    namespace Utils {

        std::string PasswordHasher::hash(const std::string& password) {
            std::uint32_t h = 5381;
            for (unsigned char c : password) {
                h = ((h << 5) + h) + c;
            }
            std::ostringstream ss;
            ss << std::hex << h;
            return ss.str();
        }

        std::size_t utf8Length(const std::string& s) {
            std::size_t len = 0;
            for (unsigned char c : s) {
                if ((c & 0xC0) != 0x80) ++len; 
            }
            return len;
        }

        std::string padUtf8(const std::string& s, std::size_t width) {
            std::size_t len = utf8Length(s);
            if (len >= width) return s;
            return s + std::string(width - len, ' ');
        }

        std::string padUtf8Left(const std::string& s, std::size_t width) {
            std::size_t len = utf8Length(s);
            if (len >= width) return s;
            return std::string(width - len, ' ') + s;
        }

        std::string padCenter(const std::string& s, std::size_t width) {
            std::size_t len = utf8Length(s);
            if (len >= width) return s;
            std::size_t left = (width - len) / 2;
            return std::string(left, ' ') + s + std::string(width - len - left, ' ');
        }

        std::string truncateUtf8(const std::string& s, std::size_t maxLen) {
            if (utf8Length(s) <= maxLen) return s;
            if (maxLen == 0) return "";
            std::string out;
            std::size_t count = 0;
            for (std::size_t i = 0; i < s.size(); ++i) {
                unsigned char c = static_cast<unsigned char>(s[i]);
                if ((c & 0xC0) != 0x80) {
                    if (count == maxLen - 1) break;
                    ++count;
                }
                out += s[i];
            }
            return out + "…";
        }

        std::string toLowerUtf8(const std::string& s) {
            std::string out;
            out.reserve(s.size());
            for (std::size_t i = 0; i < s.size();) {
                unsigned char c = static_cast<unsigned char>(s[i]);
                if (c < 0x80) {
                    out += static_cast<char>(std::tolower(c));
                    ++i;
                } else if ((c & 0xE0) == 0xC0 && i + 1 < s.size()) {
                    unsigned cp = ((c & 0x1Fu) << 6) | (static_cast<unsigned char>(s[i + 1]) & 0x3Fu);
                    if (cp >= 0x0410 && cp <= 0x042F) cp += 0x20;      // А-Я -> а-я
                    else if (cp == 0x0401) cp = 0x0451;                 // Ё -> ё
                    out += static_cast<char>(0xC0 | (cp >> 6));
                    out += static_cast<char>(0x80 | (cp & 0x3F));
                    i += 2;
                } else {
                    out += s[i];
                    ++i;
                }
            }
            return out;
        }

        std::string currentDate() {
            std::time_t t = std::time(nullptr);
            std::tm tmBuf{};
#if defined(_WIN32)
            localtime_s(&tmBuf, &t);
#else
            localtime_r(&t, &tmBuf);
#endif
            std::ostringstream oss;
            oss << std::put_time(&tmBuf, "%d.%m.%Y");
            return oss.str();
        }

        bool isValidDate(int d, int m, int y) {
            if (m < 1 || m > 12 || d < 1 || y < 1) return false;
            static const int days[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
            int maxDay = days[m - 1];
            bool leap = (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
            if (m == 2 && leap) maxDay = 29;
            return d <= maxDay;
        }

        int dateKey(const std::string& s) {
            if (s.size() != 10 || s[2] != '.' || s[5] != '.') return 0;
            for (std::size_t i = 0; i < s.size(); ++i) {
                if (i == 2 || i == 5) continue;
                if (!std::isdigit(static_cast<unsigned char>(s[i]))) return 0;
            }
            int d = std::stoi(s.substr(0, 2));
            int m = std::stoi(s.substr(3, 2));
            int y = std::stoi(s.substr(6, 4));
            return y * 10000 + m * 100 + d;
        }

        std::string formatNumber(double value) {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2) << value;
            std::string s = oss.str();
            if (s.find('.') != std::string::npos) {
                s.erase(s.find_last_not_of('0') + 1);
                if (!s.empty() && s.back() == '.') s.pop_back();
            }
            if (s == "-0") s = "0";
            return s;
        }

        std::string zeroPad(int value, int width) {
            std::string s = std::to_string(value);
            if (static_cast<int>(s.size()) < width) s = std::string(width - s.size(), '0') + s;
            return s;
        }

        std::vector<std::string> split(const std::string& s, char delimiter) {
            std::vector<std::string> parts;
            std::string current;
            std::istringstream iss(s);
            while (std::getline(iss, current, delimiter)) parts.push_back(current);
            if (!s.empty() && s.back() == delimiter) parts.push_back("");
            return parts;
        }

        int readKey() {
#if defined(_WIN32)
            while (true) {
                int ch = _getch();
                if (ch == 0 || ch == 224) { _getch(); continue; }
                return ch;
            }
#else
            if (!isatty(STDIN_FILENO)) {
                std::string discarded;
                if (!std::getline(std::cin, discarded)) std::exit(0);
                return '\n';
            }
            termios oldt{};
            tcgetattr(STDIN_FILENO, &oldt);
            termios newt = oldt;
            newt.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
            tcsetattr(STDIN_FILENO, TCSANOW, &newt);
            unsigned char ch = 0;
            ssize_t n = read(STDIN_FILENO, &ch, 1);
            tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
            if (n <= 0) std::exit(0);
            return ch;
#endif
        }

    } 
} 
