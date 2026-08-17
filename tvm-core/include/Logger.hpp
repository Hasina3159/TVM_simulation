#pragma once

#include "IObserver.hpp"

namespace tvm::core {

/// Observateur concret : journalise chaque transition sur stdout, horodatée.
class Logger final : public IObserver {
public:
    void surChangementEtat(const std::string& etatPrecedent,
                            const std::string& nouvelEtat) override;
};

} // namespace tvm::core
