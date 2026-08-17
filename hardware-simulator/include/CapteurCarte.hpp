#pragma once

#include "ICapteur.hpp"

namespace tvm::hardware {

/// Simule l'insertion d'une carte bancaire.
class CapteurCarte final : public ICapteur {
public:
    using ICapteur::ICapteur;

    std::string topic() const override;
    std::string genererPayload() override;

private:
    int compteurCarte_ = 0;
};

} // namespace tvm::hardware
