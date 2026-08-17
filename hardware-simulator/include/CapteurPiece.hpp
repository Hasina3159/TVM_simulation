#pragma once

#include "CaisseSimulee.hpp"
#include "ICapteur.hpp"
#include "IPublisher.hpp"

namespace tvm::hardware {

/// Simule l'insertion de pièces/billets et alimente la caisse partagée.
class CapteurPiece final : public ICapteur {
public:
    CapteurPiece(IPublisher& publisher, int intervalleMs, CaisseSimulee& caisse);

    std::string topic() const override;
    std::string genererPayload() override;

private:
    CaisseSimulee& caisse_;
};

} // namespace tvm::hardware
