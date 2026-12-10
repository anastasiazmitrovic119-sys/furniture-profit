#include "Report.h"
#include "Exceptions.h"
#include "Utils.h"

namespace FurnitureSalon {

    ProfitReport::ProfitReport(std::string title, int periods)
        : data(nullptr), periods(periods), title(std::move(title)) {
        if (periods <= 0) throw ValidationException("число периодов отчёта должно быть положительным");
        data = new double[3 * static_cast<std::size_t>(periods)];
        for (int i = 0; i < 3 * periods; ++i) data[i] = 0.0;
    }

    ProfitReport::ProfitReport(const ProfitReport& other)
        : data(nullptr), periods(other.periods), title(other.title) {
        data = new double[3 * static_cast<std::size_t>(periods)];
        for (int i = 0; i < 3 * periods; ++i) data[i] = other.data[i];
    }

    ProfitReport& ProfitReport::operator=(const ProfitReport& other) {
        if (this == &other) return *this;
        double* fresh = new double[3 * static_cast<std::size_t>(other.periods)];
        for (int i = 0; i < 3 * other.periods; ++i) fresh[i] = other.data[i];
        delete[] data;
        data = fresh;
        periods = other.periods;
        title = other.title;
        return *this;
    }

    ProfitReport::~ProfitReport() { delete[] data; }

    void ProfitReport::addSale(int periodIndex, double revenue, double profit) {
        if (periodIndex < 0 || periodIndex >= periods) throw ValidationException("некорректный номер периода");
        data[3 * periodIndex] += 1.0;
        data[3 * periodIndex + 1] += revenue;
        data[3 * periodIndex + 2] += profit;
    }

    int ProfitReport::salesAt(int i) const {
        if (i < 0 || i >= periods) throw ValidationException("некорректный номер периода");
        return static_cast<int>(data[3 * i]);
    }

    double ProfitReport::revenueAt(int i) const {
        if (i < 0 || i >= periods) throw ValidationException("некорректный номер периода");
        return data[3 * i + 1];
    }

    double ProfitReport::profitAt(int i) const {
        if (i < 0 || i >= periods) throw ValidationException("некорректный номер периода");
        return data[3 * i + 2];
    }

    double ProfitReport::totalRevenue() const {
        double sum = 0.0;
        for (int i = 0; i < periods; ++i) sum += data[3 * i + 1];
        return sum;
    }

    double ProfitReport::totalProfit() const {
        double sum = 0.0;
        for (int i = 0; i < periods; ++i) sum += data[3 * i + 2];
        return sum;
    }

    int ProfitReport::totalSales() const {
        int sum = 0;
        for (int i = 0; i < periods; ++i) sum += static_cast<int>(data[3 * i]);
        return sum;
    }

    int ProfitReport::bestPeriod() const {
        int best = 0;
        for (int i = 1; i < periods; ++i)
            if (data[3 * i + 2] > data[3 * best + 2]) best = i;
        return best;
    }

    std::ostream& operator<<(std::ostream& out, const ProfitReport& r) {
        out << r.title << ": продаж " << r.totalSales() << ", выручка "
            << Utils::formatNumber(r.totalRevenue()) << " руб., прибыль "
            << Utils::formatNumber(r.totalProfit()) << " руб.";
        return out;
    }

} 
