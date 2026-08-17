#pragma once

#include "IEtat.hpp"

namespace tvm::core {

/// Accumulation du montant inséré (pièces/carte) jusqu'au seuil requis.
class EtatPaiement final : public IEtat {
public:
    std::string nom() const override { return "Paiement"; }

    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                             const Evenement& evenement) override;
};

} // namespace tvm::core
