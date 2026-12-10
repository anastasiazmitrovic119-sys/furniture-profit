#pragma once
#include <memory>
#include <string>
#include <iostream>
#include "Product.h"

namespace FurnitureSalon {

    // Паттерн «Фабричный метод»: создание конкретных наследников абстрактного Product
    class ProductFactory {
    public:
        static std::unique_ptr<Product> createUpholstered(
            int id, std::string name, double purchasePrice, double retailPrice, int quantity,
            int supplierId, std::string material, int warranty,
            std::string fabricType, double fittingCost);

        static std::unique_ptr<Product> createCabinet(
            int id, std::string name, double purchasePrice, double retailPrice, int quantity,
            int supplierId, std::string material, int warranty,
            std::string boardType, double assemblyCost);

        static std::unique_ptr<Product> readFromBinary(std::istream& in);
    };

} 
