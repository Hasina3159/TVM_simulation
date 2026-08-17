#pragma once

#include "ICapteur.hpp"
#include <vector>

namespace tvm::hardware {

/// Simule la sélection d'une destination/titre par l'usager.
class CapteurSelection final : public ICapteur {
public:
    using ICapteur::ICapteur;

    std::string topic() const override;
    std::string genererPayload() override;

private:
    static const std::vector<std::string> destinationsPossibles_;
};

} // namespace tvm::hardware
