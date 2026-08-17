#include "EtatImpression.hpp"

#include "EtatErreur.hpp"
#include "EtatTermine.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

std::unique_ptr<IEtat> EtatImpression::traiterEvenement(MachineEtats& machine,
                                                         const Evenement& evenement) {
    switch (evenement.type) {
        case TypeEvenement::Panne:
            if (!evenement.typePanne.empty() && evenement.typePanne != "aucune") {
                // Un bourrage papier pendant l'impression est le cas critique
                // qu'on veut précisément pouvoir démontrer en entretien.
                return std::make_unique<EtatErreur>(evenement.typePanne);
            }
            return nullptr;

        default:
            // Dans cette simulation, l'impression est instantanée : tout
            // événement "neutre" (ou l'absence de panne) fait progresser
            // vers Terminé. Dans une implémentation réelle, ce serait un
            // événement dédié "ImpressionTerminee" émis par le matériel.
            machine.reinitialiserMontant();
            return std::make_unique<EtatTermine>();
    }
}

} // namespace tvm::core
