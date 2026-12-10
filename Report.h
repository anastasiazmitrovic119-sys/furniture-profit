#pragma once
#include <string>
#include <iostream>

namespace FurnitureSalon {

    class ProfitReport {
        double* data;      
        int periods;
        std::string title;

    public:
        explicit ProfitReport(std::string title, int periods = 12);
        ProfitReport(const ProfitReport& other);
        ProfitReport& operator=(const ProfitReport& other);
        ~ProfitReport();

        void addSale(int periodIndex, double revenue, double profit);

        int size() const { return periods; }
        const std::string& getTitle() const { return title; }
        int salesAt(int index) const;
        double revenueAt(int index) const;
        double profitAt(int index) const;

        double totalRevenue() const;
        double totalProfit() const;
        int totalSales() const;
        int bestPeriod() const;   

        friend std::ostream& operator<<(std::ostream& out, const ProfitReport& r);
    };

} 
