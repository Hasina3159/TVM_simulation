#include "EtatIdle.hpp"

#include "EtatErreur.hpp"
#include "EtatSelectionDestination.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

std::unique_ptr<IEtat> EtatIdle::traiterEvenement(MachineEtats& /*machine*/,
                                                   const Evenement& evenement) {
    switch (evenement.type) {
        case TypeEvenement::Selection:
            return std::make_unique<EtatSelectionDestination>(evenement.destination);
        case TypeEvenement::Panne:
            if (!evenement.typePanne.empty() && evenement.typePanne != "aucune") {
                return std::make_unique<EtatErreur>(evenement.typePanne);
            }
            return nullptr;
        default:
            // Idle ignore les autres événements (pièce insérée hors contexte, etc.)
            return nullptr;
    }
}

} // namespace tvm::core
