#pragma once

#include "IEtat.hpp"

namespace tvm::core {

/// Impression simulée du titre de transport.
class EtatImpression final : public IEtat {
public:
    std::string nom() const override { return "Impression"; }

    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                             const Evenement& evenement) override;
};

} // namespace tvm::core
