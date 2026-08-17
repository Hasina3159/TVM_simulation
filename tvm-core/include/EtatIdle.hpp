#pragma once

#include "IEtat.hpp"

namespace tvm::core {

/// État initial : en attente d'une sélection de destination.
class EtatIdle final : public IEtat {
public:
    std::string nom() const override { return "Idle"; }

    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                             const Evenement& evenement) override;
};

} // namespace tvm::core
