#pragma once

#include "IEtat.hpp"

namespace tvm::core {

/// État atteint depuis n'importe quel état en cas de panne matérielle.
class EtatErreur final : public IEtat {
public:
    explicit EtatErreur(std::string raison) : raison_(std::move(raison)) {}

    std::string nom() const override { return "Erreur"; }
    const std::string& raison() const { return raison_; }

    std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                             const Evenement& evenement) override;

private:
    std::string raison_;
};

} // namespace tvm::core
