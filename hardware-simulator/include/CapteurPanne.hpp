#pragma once

#include "ICapteur.hpp"

namespace tvm::hardware {

/// Simule une panne occasionnelle (bourrage papier, capteur défaillant).
/// Intervalle volontairement plus long : une panne doit rester rare.
class CapteurPanne final : public ICapteur {
public:
    using ICapteur::ICapteur;

    std::string topic() const override;
    std::string genererPayload() override;
};

} // namespace tvm::hardware
