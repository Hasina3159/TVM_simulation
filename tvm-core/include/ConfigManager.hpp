#pragma once

#include <string>

namespace tvm::core {

/**
 * @brief Gestionnaire de configuration global, sous forme de Singleton.
 *
 * Implémentation "Meyers' Singleton" : la variable statique locale à
 * instance() est initialisée au premier appel et sa construction est
 * garantie thread-safe par le standard C++11 (magic statics), sans
 * verrou explicite ni risque de double initialisation.
 *
 * À discuter en entretien : alternative avec std::call_once,
 * inconvénients du Singleton (état global, testabilité réduite) et
 * pourquoi l'injection de dépendance est souvent préférée en production.
 */
class ConfigManager {
public:
    static ConfigManager& instance() {
        static ConfigManager instanceUnique;
        return instanceUnique;
    }

    ConfigManager(const ConfigManager&) = delete;
    ConfigManager& operator=(const ConfigManager&) = delete;

    int timeoutInactiviteSecondes() const { return timeoutInactiviteSecondes_; }
    void definirTimeoutInactivite(int secondes) { timeoutInactiviteSecondes_ = secondes; }

    long montantMinimumRequis() const { return montantMinimumRequis_; }
    void definirMontantMinimumRequis(long montant) { montantMinimumRequis_ = montant; }

private:
    ConfigManager() = default;

    int timeoutInactiviteSecondes_ = 30;
    long montantMinimumRequis_ = 500; // MGA
};

} // namespace tvm::core
