#pragma once

#include "IEtat.hpp"

namespace tvm::core {

/// Transaction terminée avec succès ; retour automatique à Idle.
class EtatTermine final : public IEtat {
public:
    std::string nom() const override { return "Termine"; }

    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                             const Evenement& evenement) override;
};

} // namespace tvm::core
