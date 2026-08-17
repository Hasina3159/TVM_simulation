#include "CapteurPiece.hpp"

#include <cstdlib>
#include <sstream>

namespace tvm::hardware {

CapteurPiece::CapteurPiece(IPublisher& publisher, int intervalleMs, CaisseSimulee& caisse)
    : ICapteur(publisher, intervalleMs), caisse_(caisse) {}

std::string CapteurPiece::topic() const {
    return "tvm/hardware/piece";
}

std::string CapteurPiece::genererPayload() {
    // Montant aléatoire simulé, multiple de 100 MGA entre 100 et 2000.
    const long montant = 100 * (1 + (std::rand() % 20));
    caisse_.ajouterMontant(montant);
    caisse_.incrementerEvenements();

    std::ostringstream oss;
    oss << R"({"montant":)" << montant << R"(,"devise":"MGA"})";
    return oss.str();
}

} // namespace tvm::hardware
