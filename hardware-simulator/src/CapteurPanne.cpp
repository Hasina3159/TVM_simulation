#include "CapteurPanne.hpp"

#include <array>
#include <cstdlib>
#include <sstream>

namespace tvm::hardware {

std::string CapteurPanne::topic() const {
    return "tvm/hardware/panne";
}

std::string CapteurPanne::genererPayload() {
    static const std::array<const char*, 2> typesPanne = {"bourrage_papier", "capteur_defaillant"};
    // Une panne ne survient statistiquement qu'une fois sur 5 cycles.
    const bool panneReelle = (std::rand() % 5) == 0;
    const char* type = panneReelle ? typesPanne[std::rand() % typesPanne.size()] : "aucune";

    std::ostringstream oss;
    oss << R"({"type":")" << type << R"("})";
    return oss.str();
}

} // namespace tvm::hardware
