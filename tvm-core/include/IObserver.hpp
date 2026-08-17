#pragma once

#include <string>

namespace tvm::core {

/**
 * @brief Interface d'un observateur notifié à chaque transition d'état.
 *
 * Design pattern Observer : découple la MachineEtats (le sujet) des
 * composants intéressés par ses changements (ex. un logger, un futur
 * module de métriques, un publisher MQTT).
 */
class IObserver {
public:
    virtual ~IObserver() = default;

    /// Appelé par le sujet à chaque transition réussie.
    virtual void surChangementEtat(const std::string& etatPrecedent,
                                    const std::string& nouvelEtat) = 0;
};

} // namespace tvm::core
