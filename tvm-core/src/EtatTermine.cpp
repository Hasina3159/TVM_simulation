#include "EtatTermine.hpp"

#include "EtatIdle.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

std::unique_ptr<IEtat> EtatTermine::traiterEvenement(MachineEtats& /*machine*/,
                                                      const Evenement& /*evenement*/) {
    // Quel que soit l'événement reçu (y compris le timeout), Terminé
    // retourne systématiquement à Idle : la transaction est close.
    return std::make_unique<EtatIdle>();
}

} // namespace tvm::core
