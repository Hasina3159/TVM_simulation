#include "EtatErreur.hpp"

#include "EtatIdle.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

std::unique_ptr<IEtat> EtatErreur::traiterEvenement(MachineEtats& machine,
                                                     const Evenement& /*evenement*/) {
    // Simplification pour la démo : n'importe quel nouvel événement reçu
    // pendant l'état Erreur est interprété comme une réinitialisation
    // (ex. intervention d'un technicien / redémarrage du module concerné).
    // En production, on distinguerait un événement explicite "acquittement".
    machine.reinitialiserMontant();
    return std::make_unique<EtatIdle>();
}

} // namespace tvm::core
