#pragma once
#include <string>
#include <vector>
#include <memory>
#include <iostream>

namespace FurnitureSalon {

    class Product {
    protected:
        int id;                 // 7-значный код товара
        std::string name;
        double purchasePrice;   // закупочная цена
        double retailPrice;     // розничная цена
        int quantity;           // остаток на складе
        int supplierId;         // 4-значный код поставщика

        static double parseMoney(const std::string& text, const std::string& what);
        static int parseInteger(const std::string& text, const std::string& what);

    public:
        Product(int id, std::string name, double purchasePrice, double retailPrice,
                int quantity, int supplierId);
        virtual ~Product() = default;

        virtual std::string category() const = 0;
        virtual char typeTag() const = 0;
        virtual double additionalCosts() const = 0;     
        virtual std::unique_ptr<Product> clone() const = 0;

        virtual double profitPerUnit() const;

        virtual void writeBinary(std::ostream& out) const;

        virtual std::vector<std::string> extraFieldNames() const;
        virtual std::vector<std::string> extraFieldValues() const;
        virtual void setExtraField(std::size_t index, const std::string& value);

        double totalCostPerUnit() const { return purchasePrice + additionalCosts(); }
        double marginPercent() const;

        int getId() const { return id; }
        const std::string& getName() const { return name; }
        double getPurchasePrice() const { return purchasePrice; }
        double getRetailPrice() const { return retailPrice; }
        int getQuantity() const { return quantity; }
        int getSupplierId() const { return supplierId; }

        void setName(const std::string& newName);          
        void setPurchasePrice(double value);               
        void setRetailPrice(double value);
        void setQuantity(int value);
        void setSupplierId(int value);
        void reduceStock(int amount);

        bool operator==(const Product& other) const;
        bool operator<(const Product& other) const;         

        friend std::ostream& operator<<(std::ostream& out, const Product& p);
    };

    class Furniture : public Product {
    protected:
        std::string material;
        int warrantyMonths;
        static constexpr double WARRANTY_RESERVE_PER_YEAR = 0.01; 

    public:
        Furniture(int id, std::string name, double purchasePrice, double retailPrice,
                  int quantity, int supplierId, std::string material, int warrantyMonths);

        double additionalCosts() const override;
        void writeBinary(std::ostream& out) const override;
        std::vector<std::string> extraFieldNames() const override;
        std::vector<std::string> extraFieldValues() const override;
        void setExtraField(std::size_t index, const std::string& value) override;

        const std::string& getMaterial() const { return material; }
        int getWarranty() const { return warrantyMonths; }
    };

    class UpholsteredFurniture : public Furniture {
        std::string fabricType;
        double fittingCost;     

    public:
        UpholsteredFurniture(int id, std::string name, double purchasePrice, double retailPrice,
                             int quantity, int supplierId, std::string material, int warrantyMonths,
                             std::string fabricType, double fittingCost);

        std::string category() const override { return "Мягкая мебель"; }
        char typeTag() const override { return 'U'; }
        double additionalCosts() const override;
        std::unique_ptr<Product> clone() const override;
        void writeBinary(std::ostream& out) const override;
        std::vector<std::string> extraFieldNames() const override;
        std::vector<std::string> extraFieldValues() const override;
        void setExtraField(std::size_t index, const std::string& value) override;
    };

    class CabinetFurniture : public Furniture {
        std::string boardType;
        double assemblyCost;   

    public:
        CabinetFurniture(int id, std::string name, double purchasePrice, double retailPrice,
                         int quantity, int supplierId, std::string material, int warrantyMonths,
                         std::string boardType, double assemblyCost);

        std::string category() const override { return "Корпусная мебель"; }
        char typeTag() const override { return 'C'; }
        double additionalCosts() const override;
        std::unique_ptr<Product> clone() const override;
        void writeBinary(std::ostream& out) const override;
        std::vector<std::string> extraFieldNames() const override;
        std::vector<std::string> extraFieldValues() const override;
        void setExtraField(std::size_t index, const std::string& value) override;
    };

} 
