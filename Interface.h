#pragma once
#include <string>
#include <vector>

namespace FurnitureSalon {

    class Interface {
    public:
        struct Cell {
            std::string text;
            int color;
            Cell(std::string t = "", int c = 7) : text(std::move(t)), color(c) {}
            Cell(const char* t) : text(t), color(7) {}
        };

        static void enableANSI();
        static void setColor(int color);
        static void clear();
        static void pressEnter();
        static void loading();
        static void banner(const std::string& title, int width = 35);
        static void success(const std::string& text);
        static void error(const std::string& text);
        static void warning(const std::string& text);
        static void printTable(const std::vector<std::string>& headers, const std::vector<int>& widths,
                               const std::vector<std::vector<Cell>>& rows);

        static void printBox(const std::vector<std::string>& lines, int color, int innerWidth);
        static std::vector<std::string> boxLines(const std::vector<std::string>& lines, int innerWidth);

        static int menu(const std::string& title, const std::vector<std::string>& items, int maxChoice);
        static int mainMenu();
        static int adminPanel();
        static int productsMenu();
        static int suppliersMenu();
        static int salesMenu();
        static int sellerPanel();
        static int sortMenu();
        static int searchMenu();
        static int usersManagementMenu();
        static int reportsMenu();

        static std::string readLine();
        static int proverkaInt(int minVal, int maxVal);
        static double proverkaPrice(double minVal, double maxVal);
        static std::string getString(int maxLen);
        static std::string getLoginString();
        static std::string getPassword();
        static std::string getPhone();
        static std::string getName(bool canBeEmpty);
        static std::string proverkaDate();
        static int proverkaID7();
        static int proverkaID4();

    private:
        static void printCell(const std::string& text, int colWidth);
    };

} 
