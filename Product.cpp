#include "Product.h"
#include "BinaryIO.h"
#include "Exceptions.h"
#include "Utils.h"
#include <stdexcept>

namespace FurnitureSalon {

    // Product

    double Product::parseMoney(const std::string& text, const std::string& what) {
        try {
            std::size_t pos = 0;
            double v = std::stod(text, &pos);
            if (pos != text.size()) throw std::invalid_argument("extra");
            return v;
        } catch (const std::exception&) {
            throw ValidationException("«" + what + "» должно быть числом");
        }
    }

    int Product::parseInteger(const std::string& text, const std::string& what) {
        try {
            std::size_t pos = 0;
            int v = std::stoi(text, &pos);
            if (pos != text.size()) throw std::invalid_argument("extra");
            return v;
        } catch (const std::exception&) {
            throw ValidationException("«" + what + "» должно быть целым числом");
        }
    }

    Product::Product(int id, std::string name, double purchasePrice, double retailPrice,
                     int quantity, int supplierId)
        : id(id), name(std::move(name)), purchasePrice(purchasePrice), retailPrice(retailPrice),
          quantity(quantity), supplierId(supplierId) {
        if (this->id <= 0) throw ValidationException("ID товара должен быть положительным");
        if (this->name.empty()) throw ValidationException("название товара не может быть пустым");
        if (purchasePrice <= 0.0) throw ValidationException("закупочная цена должна быть больше нуля");
        if (retailPrice <= 0.0) throw ValidationException("розничная цена должна быть больше нуля");
        if (quantity < 0) throw ValidationException("количество не может быть отрицательным");
    }

    double Product::profitPerUnit() const {
        return retailPrice - purchasePrice - additionalCosts();
    }

    double Product::marginPercent() const {
        return retailPrice > 0.0 ? profitPerUnit() / retailPrice * 100.0 : 0.0;
    }

    void Product::writeBinary(std::ostream& out) const {
        BinaryIO::writeValue<char>(out, typeTag());
        BinaryIO::writeValue<int>(out, id);
        BinaryIO::writeString(out, name);
        BinaryIO::writeValue<double>(out, purchasePrice);
        BinaryIO::writeValue<double>(out, retailPrice);
        BinaryIO::writeValue<int>(out, quantity);
        BinaryIO::writeValue<int>(out, supplierId);
    }

    std::vector<std::string> Product::extraFieldNames() const { return {}; }
    std::vector<std::string> Product::extraFieldValues() const { return {}; }

    void Product::setExtraField(std::size_t, const std::string&) {
        throw ValidationException("такого параметра у товара нет");
    }

    void Product::setName(const std::string& newName) {
        if (newName.empty()) throw ValidationException("название не может быть пустым");
        name = newName;
    }

    void Product::setPurchasePrice(double value) {
        if (value <= 0.0) throw ValidationException("закупочная цена должна быть больше нуля");
        purchasePrice = value;
    }

    void Product::setRetailPrice(double value) {
        if (value <= 0.0) throw ValidationException("розничная цена должна быть больше нуля");
        retailPrice = value;
    }

    void Product::setQuantity(int value) {
        if (value < 0) throw ValidationException("количество не может быть отрицательным");
        quantity = value;
    }

    void Product::setSupplierId(int value) {
        if (value <= 0) throw ValidationException("некорректный ID поставщика");
        supplierId = value;
    }

    void Product::reduceStock(int amount) {
        if (amount <= 0) throw ValidationException("количество для списания должно быть положительным");
        if (amount > quantity) throw ValidationException("на складе недостаточно товара");
        quantity -= amount;
    }

    bool Product::operator==(const Product& other) const { return id == other.id; }
    bool Product::operator<(const Product& other) const { return profitPerUnit() < other.profitPerUnit(); }

    std::ostream& operator<<(std::ostream& out, const Product& p) {
        out << p.name << " (" << p.category() << ")";
        return out;
    }

    // Furniture

    Furniture::Furniture(int id, std::string name, double purchasePrice, double retailPrice,
                         int quantity, int supplierId, std::string material, int warrantyMonths)
        : Product(id, std::move(name), purchasePrice, retailPrice, quantity, supplierId),
          material(std::move(material)), warrantyMonths(warrantyMonths) {
        if (this->material.empty()) throw ValidationException("материал не может быть пустым");
        if (warrantyMonths < 0) throw ValidationException("гарантия не может быть отрицательной");
    }

    double Furniture::additionalCosts() const {
        return purchasePrice * WARRANTY_RESERVE_PER_YEAR * (warrantyMonths / 12.0);
    }

    void Furniture::writeBinary(std::ostream& out) const {
        Product::writeBinary(out);
        BinaryIO::writeString(out, material);
        BinaryIO::writeValue<int>(out, warrantyMonths);
    }

    std::vector<std::string> Furniture::extraFieldNames() const {
        return { "Материал", "Гарантия (мес.)" };
    }

    std::vector<std::string> Furniture::extraFieldValues() const {
        return { material, std::to_string(warrantyMonths) };
    }

    void Furniture::setExtraField(std::size_t index, const std::string& value) {
        if (index == 0) {
            if (value.empty()) throw ValidationException("материал не может быть пустым");
            material = value;
        } else if (index == 1) {
            int m = parseInteger(value, "Гарантия");
            if (m < 0 || m > 120) throw ValidationException("гарантия должна быть от 0 до 120 месяцев");
            warrantyMonths = m;
        } else {
            Product::setExtraField(index, value);
        }
    }

    // UpholsteredFurniture

    UpholsteredFurniture::UpholsteredFurniture(int id, std::string name, double purchasePrice,
            double retailPrice, int quantity, int supplierId, std::string material, int warrantyMonths,
            std::string fabricType, double fittingCost)
        : Furniture(id, std::move(name), purchasePrice, retailPrice, quantity, supplierId,
                    std::move(material), warrantyMonths),
          fabricType(std::move(fabricType)), fittingCost(fittingCost) {
        if (this->fabricType.empty()) throw ValidationException("тип обивки не может быть пустым");
        if (fittingCost < 0.0) throw ValidationException("затраты на комплектацию не могут быть отрицательными");
    }

    double UpholsteredFurniture::additionalCosts() const {
        return Furniture::additionalCosts() + fittingCost;
    }

    std::unique_ptr<Product> UpholsteredFurniture::clone() const {
        return std::make_unique<UpholsteredFurniture>(*this);
    }

    void UpholsteredFurniture::writeBinary(std::ostream& out) const {
        Furniture::writeBinary(out);
        BinaryIO::writeString(out, fabricType);
        BinaryIO::writeValue<double>(out, fittingCost);
    }

    std::vector<std::string> UpholsteredFurniture::extraFieldNames() const {
        auto names = Furniture::extraFieldNames();
        names.push_back("Тип обивки");
        names.push_back("Затраты на комплектацию (руб.)");
        return names;
    }

    std::vector<std::string> UpholsteredFurniture::extraFieldValues() const {
        auto values = Furniture::extraFieldValues();
        values.push_back(fabricType);
        values.push_back(Utils::formatNumber(fittingCost));
        return values;
    }

    void UpholsteredFurniture::setExtraField(std::size_t index, const std::string& value) {
        if (index == 2) {
            if (value.empty()) throw ValidationException("тип обивки не может быть пустым");
            fabricType = value;
        } else if (index == 3) {
            double v = parseMoney(value, "Затраты на комплектацию");
            if (v < 0.0) throw ValidationException("затраты не могут быть отрицательными");
            fittingCost = v;
        } else {
            Furniture::setExtraField(index, value);
        }
    }

    // CabinetFurniture

    CabinetFurniture::CabinetFurniture(int id, std::string name, double purchasePrice,
            double retailPrice, int quantity, int supplierId, std::string material, int warrantyMonths,
            std::string boardType, double assemblyCost)
        : Furniture(id, std::move(name), purchasePrice, retailPrice, quantity, supplierId,
                    std::move(material), warrantyMonths),
          boardType(std::move(boardType)), assemblyCost(assemblyCost) {
        if (this->boardType.empty()) throw ValidationException("тип плитного материала не может быть пустым");
        if (assemblyCost < 0.0) throw ValidationException("затраты на сборку не могут быть отрицательными");
    }

    double CabinetFurniture::additionalCosts() const {
        return Furniture::additionalCosts() + assemblyCost;
    }

    std::unique_ptr<Product> CabinetFurniture::clone() const {
        return std::make_unique<CabinetFurniture>(*this);
    }

    void CabinetFurniture::writeBinary(std::ostream& out) const {
        Furniture::writeBinary(out);
        BinaryIO::writeString(out, boardType);
        BinaryIO::writeValue<double>(out, assemblyCost);
    }

    std::vector<std::string> CabinetFurniture::extraFieldNames() const {
        auto names = Furniture::extraFieldNames();
        names.push_back("Тип плитного материала");
        names.push_back("Затраты на сборку и доставку (руб.)");
        return names;
    }

    std::vector<std::string> CabinetFurniture::extraFieldValues() const {
        auto values = Furniture::extraFieldValues();
        values.push_back(boardType);
        values.push_back(Utils::formatNumber(assemblyCost));
        return values;
    }

    void CabinetFurniture::setExtraField(std::size_t index, const std::string& value) {
        if (index == 2) {
            if (value.empty()) throw ValidationException("тип плитного материала не может быть пустым");
            boardType = value;
        } else if (index == 3) {
            double v = parseMoney(value, "Затраты на сборку");
            if (v < 0.0) throw ValidationException("затраты не могут быть отрицательными");
            assemblyCost = v;
        } else {
            Furniture::setExtraField(index, value);
        }
    }

} 
