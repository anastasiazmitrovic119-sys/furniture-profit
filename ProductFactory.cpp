#include "ProductFactory.h"
#include "BinaryIO.h"
#include "Exceptions.h"

namespace FurnitureSalon {

    std::unique_ptr<Product> ProductFactory::createUpholstered(
        int id, std::string name, double purchasePrice, double retailPrice, int quantity,
        int supplierId, std::string material, int warranty,
        std::string fabricType, double fittingCost) {
        return std::make_unique<UpholsteredFurniture>(id, std::move(name), purchasePrice, retailPrice,
            quantity, supplierId, std::move(material), warranty, std::move(fabricType), fittingCost);
    }

    std::unique_ptr<Product> ProductFactory::createCabinet(
        int id, std::string name, double purchasePrice, double retailPrice, int quantity,
        int supplierId, std::string material, int warranty,
        std::string boardType, double assemblyCost) {
        return std::make_unique<CabinetFurniture>(id, std::move(name), purchasePrice, retailPrice,
            quantity, supplierId, std::move(material), warranty, std::move(boardType), assemblyCost);
    }

    std::unique_ptr<Product> ProductFactory::readFromBinary(std::istream& in) {
        if (in.peek() == std::istream::traits_type::eof()) return nullptr;

        char tag = BinaryIO::readValue<char>(in);
        int id = BinaryIO::readValue<int>(in);
        std::string name = BinaryIO::readString(in);
        double purchase = BinaryIO::readValue<double>(in);
        double retail = BinaryIO::readValue<double>(in);
        int quantity = BinaryIO::readValue<int>(in);
        int supplierId = BinaryIO::readValue<int>(in);
        std::string material = BinaryIO::readString(in);
        int warranty = BinaryIO::readValue<int>(in);

        if (tag == 'U') {
            std::string fabric = BinaryIO::readString(in);
            double fitting = BinaryIO::readValue<double>(in);
            return createUpholstered(id, name, purchase, retail, quantity, supplierId,
                                     material, warranty, fabric, fitting);
        }
        if (tag == 'C') {
            std::string board = BinaryIO::readString(in);
            double assembly = BinaryIO::readValue<double>(in);
            return createCabinet(id, name, purchase, retail, quantity, supplierId,
                                 material, warranty, board, assembly);
        }
        throw FileException("неизвестный тип товара в файле данных");
    }

} 
