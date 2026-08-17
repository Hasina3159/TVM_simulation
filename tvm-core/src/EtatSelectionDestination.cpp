#include "EtatSelectionDestination.hpp"

#include "EtatErreur.hpp"
#include "EtatIdle.hpp"
#include "EtatPaiement.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

std::unique_ptr<IEtat> EtatSelectionDestination::traiterEvenement(MachineEtats& machine,
                                                                    const Evenement& evenement) {
    switch (evenement.type) {
        case TypeEvenement::Piece:
        case TypeEvenement::Carte:
            // Le paiement commence dès la première insertion.
            machine.reinitialiserMontant();
            if (evenement.type == TypeEvenement::Piece) {
                machine.accumulerMontant(evenement.montant);
            }
            return std::make_unique<EtatPaiement>();
        case TypeEvenement::Panne:
            if (!evenement.typePanne.empty() && evenement.typePanne != "aucune") {
                return std::make_unique<EtatErreur>(evenement.typePanne);
            }
            return nullptr;
        case TypeEvenement::TimeoutInactivite:
            // Aucune activité depuis trop longtemps : on repart de zéro.
            return std::make_unique<EtatIdle>();
        default:
            return nullptr;
    }
}

} // namespace tvm::core
