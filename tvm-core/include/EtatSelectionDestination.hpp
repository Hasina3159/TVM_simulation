#pragma once

#include "IEtat.hpp"

namespace tvm::core {

/// Une destination a été choisie ; on attend le paiement.
class EtatSelectionDestination final : public IEtat {
public:
    explicit EtatSelectionDestination(std::string destination)
        : destination_(std::move(destination)) {}

    std::string nom() const override { return "SelectionDestination"; }

    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                             const Evenement& evenement) override;

private:
    std::string destination_;
};

} // namespace tvm::core
