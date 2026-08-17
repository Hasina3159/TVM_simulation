#include "CapteurFactory.hpp"

#include <stdexcept>

#include "CapteurCarte.hpp"
#include "CapteurPanne.hpp"
#include "CapteurPiece.hpp"
#include "CapteurSelection.hpp"

namespace tvm::hardware {

std::unique_ptr<ICapteur> CapteurFactory::creer(
    TypeCapteur type,
    IPublisher& publisher,
    int intervalleMs,
    CaisseSimulee& caisse) {

    switch (type) {
        case TypeCapteur::Piece:
            return std::make_unique<CapteurPiece>(publisher, intervalleMs, caisse);
        case TypeCapteur::Carte:
            return std::make_unique<CapteurCarte>(publisher, intervalleMs);
        case TypeCapteur::Selection:
            return std::make_unique<CapteurSelection>(publisher, intervalleMs);
        case TypeCapteur::Panne:
            // Les pannes surviennent sur un intervalle plus long (x3).
            return std::make_unique<CapteurPanne>(publisher, intervalleMs * 3);
    }
    throw std::invalid_argument("CapteurFactory::creer : type de capteur inconnu");
}

} // namespace tvm::hardware
