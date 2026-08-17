#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <vector>

#include "CaisseSimulee.hpp"
#include "CapteurFactory.hpp"
#include "MqttPublisher.hpp"

namespace {

std::string lireEnv(const char* nom, const std::string& valeurParDefaut) {
    const char* valeur = std::getenv(nom);
    return valeur != nullptr ? std::string(valeur) : valeurParDefaut;
}

int lireEnvInt(const char* nom, int valeurParDefaut) {
    const char* valeur = std::getenv(nom);
    return valeur != nullptr ? std::atoi(valeur) : valeurParDefaut;
}

} // namespace

int main() {
    using namespace tvm::hardware;

    const std::string host = lireEnv("MQTT_BROKER_HOST", "localhost");
    const int port = lireEnvInt("MQTT_BROKER_PORT", 1883);
    const int intervalleMs = lireEnvInt("EVENT_INTERVAL_MS", 4000);

    std::cout << "=== hardware-simulator ===\n";
    std::cout << "Broker MQTT : " << host << ":" << port << " (intervalle=" << intervalleMs << "ms)\n";

    MqttPublisher publisher(host, port, "hardware-simulator");
    CaisseSimulee caisse;

    // Un thread par type de capteur (cf. CDC section 3.1).
    std::vector<std::unique_ptr<ICapteur>> capteurs;
    capteurs.push_back(CapteurFactory::creer(TypeCapteur::Piece, publisher, intervalleMs, caisse));
    capteurs.push_back(CapteurFactory::creer(TypeCapteur::Carte, publisher, intervalleMs, caisse));
    capteurs.push_back(CapteurFactory::creer(TypeCapteur::Selection, publisher, intervalleMs, caisse));
    capteurs.push_back(CapteurFactory::creer(TypeCapteur::Panne, publisher, intervalleMs, caisse));

    for (auto& capteur : capteurs) {
        capteur->demarrer();
    }

    std::cout << "Capteurs démarrés. Ctrl+C pour arrêter.\n";

    // Boucle principale : le programme tourne indéfiniment (conteneur long-lived).
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(30));
        std::cout << "[main] Caisse cumulée=" << caisse.totalCollecte()
                  << " MGA, événements=" << caisse.nombreEvenements() << '\n';
    }

    // Non atteint en fonctionnement normal ; conservé pour lisibilité RAII
    // si un mécanisme d'arrêt propre (signal handler) est ajouté plus tard.
    for (auto& capteur : capteurs) {
        capteur->arreter();
    }
    return 0;
}
