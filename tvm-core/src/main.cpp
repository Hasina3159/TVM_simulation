#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>

#include "ConfigManager.hpp"
#include "Logger.hpp"
#include "MachineEtats.hpp"
#include "MqttClient.hpp"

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
    using namespace tvm::core;

    const std::string host = lireEnv("MQTT_BROKER_HOST", "localhost");
    const int port = lireEnvInt("MQTT_BROKER_PORT", 1883);

    std::cout << "=== tvm-core ===\n";
    std::cout << "Broker MQTT : " << host << ":" << port << '\n';

    // Configuration via le Singleton (valeurs par défaut ajustables ici).
    ConfigManager::instance().definirTimeoutInactivite(30);
    ConfigManager::instance().definirMontantMinimumRequis(500);

    MachineEtats machine;

    Logger logger;
    machine.ajouterObservateur(&logger);

    MqttClient mqttClient(host, port, "tvm-core", machine);
    machine.ajouterObservateur(&mqttClient);
    mqttClient.demarrer();

    // Publie l'état initial pour que le frontend l'affiche dès la connexion.
    mqttClient.surChangementEtat("(demarrage)", machine.etatCourant());

    std::cout << "tvm-core prêt. État courant : " << machine.etatCourant() << '\n';

    // Boucle de supervision du timeout d'inactivité (cf. CDC 3.2).
    while (true) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
        machine.verifierTimeout(1);
    }

    return 0;
}
