#include "EtatPaiement.hpp"

#include "ConfigManager.hpp"
#include "EtatErreur.hpp"
#include "EtatIdle.hpp"
#include "EtatImpression.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

std::unique_ptr<IEtat> EtatPaiement::traiterEvenement(MachineEtats& machine,
                                                       const Evenement& evenement) {
    switch (evenement.type) {
        case TypeEvenement::Piece:
            machine.accumulerMontant(evenement.montant);
            if (machine.montantAccumule() >= ConfigManager::instance().montantMinimumRequis()) {
                return std::make_unique<EtatImpression>();
            }
            // Montant encore insuffisant : on reste en Paiement.
            return nullptr;

        case TypeEvenement::Carte:
            // Paiement carte : on considère le montant couvert immédiatement.
            return std::make_unique<EtatImpression>();

        case TypeEvenement::Panne:
            if (!evenement.typePanne.empty() && evenement.typePanne != "aucune") {
                return std::make_unique<EtatErreur>(evenement.typePanne);
            }
            return nullptr;

        case TypeEvenement::TimeoutInactivite:
            // Le client a abandonné en cours de paiement : retour à Idle (cf. CDC 3.2).
            machine.reinitialiserMontant();
            return std::make_unique<EtatIdle>();

        default:
            return nullptr;
    }
}

} // namespace tvm::core
