#pragma once

#include <atomic>
#include <string>
#include <thread>

#include "IPublisher.hpp"

namespace tvm::hardware {

/**
 * @brief Interface commune à tous les capteurs simulés.
 *
 * Chaque capteur concret tourne dans son propre thread (démarré par
 * demarrer()) et publie périodiquement un événement JSON sur son topic.
 */
class ICapteur {
public:
    explicit ICapteur(IPublisher& publisher, int intervalleMs)
        : publisher_(publisher), intervalleMs_(intervalleMs) {}

    virtual ~ICapteur() = default;

    /// Nom du topic MQTT sur lequel ce capteur publie.
    virtual std::string topic() const = 0;

    /// Construit dynamiquement le payload JSON de l'événement.
    virtual std::string genererPayload() = 0;

    /// Démarre le thread de simulation.
    void demarrer() {
        enCours_.store(true);
        thread_ = std::thread(&ICapteur::boucle, this);
    }

    /// Arrête proprement le thread (join dans le destructeur des dérivées si besoin).
    void arreter() {
        enCours_.store(false);
        if (thread_.joinable()) {
            thread_.join();
        }
    }

protected:
    IPublisher& publisher_;
    int intervalleMs_;
    std::atomic<bool> enCours_{false};

private:
    void boucle() {
        while (enCours_.load()) {
            publisher_.publier(topic(), genererPayload());
            std::this_thread::sleep_for(std::chrono::milliseconds(intervalleMs_));
        }
    }

    std::thread thread_;
};

} // namespace tvm::hardware
