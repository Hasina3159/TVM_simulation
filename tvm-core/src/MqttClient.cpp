#include "MqttClient.hpp"

#include <iostream>
#include <nlohmann/json.hpp>

#include "Evenement.hpp"
#include "MachineEtats.hpp"

namespace tvm::core {

using json = nlohmann::json;

namespace {
constexpr const char* TOPIC_ETAT = "tvm/core/etat";
constexpr const char* TOPIC_LOG = "tvm/core/log";
} // namespace

MqttClient::MqttClient(const std::string& host, int port, const std::string& clientId,
                        MachineEtats& machine)
    : machine_(machine) {
    const std::string serverUri = "tcp://" + host + ":" + std::to_string(port);
    client_ = std::make_unique<mqtt::async_client>(serverUri, clientId);
    client_->set_callback(*this);

    mqtt::connect_options connOpts;
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(true);

    try {
        client_->connect(connOpts)->wait();
        std::cout << "[MqttClient] Connecté à " << serverUri << " (clientId=" << clientId << ")\n";
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttClient] Erreur de connexion : " << e.what() << '\n';
        throw;
    }
}

MqttClient::~MqttClient() {
    if (client_ && client_->is_connected()) {
        try {
            client_->disconnect()->wait();
        } catch (const mqtt::exception&) {
            // Le destructeur ne doit jamais laisser fuiter une exception.
        }
    }
}

void MqttClient::demarrer() {
    try {
        client_->subscribe("tvm/hardware/#", 1)->wait();
        std::cout << "[MqttClient] Abonné à tvm/hardware/#\n";
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttClient] Échec d'abonnement : " << e.what() << '\n';
    }
}

void MqttClient::surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) {
    json etatJson;
    etatJson["etat"] = nouvelEtat;
    etatJson["timestamp"] = std::time(nullptr);
    publier(TOPIC_ETAT, etatJson.dump());

    json logJson;
    logJson["message"] = "Transition " + etatPrecedent + " -> " + nouvelEtat;
    publier(TOPIC_LOG, logJson.dump());
}

void MqttClient::message_arrived(mqtt::const_message_ptr msg) {
    traiterMessageHardware(msg->get_topic(), msg->to_string());
}

void MqttClient::connection_lost(const std::string& cause) {
    std::cerr << "[MqttClient] Connexion perdue : " << cause << '\n';
}

void MqttClient::traiterMessageHardware(const std::string& topic, const std::string& payload) {
    try {
        const json donnees = json::parse(payload);
        Evenement evenement;

        if (topic == "tvm/hardware/piece") {
            evenement.type = TypeEvenement::Piece;
            evenement.montant = donnees.value("montant", 0);
        } else if (topic == "tvm/hardware/carte") {
            evenement.type = TypeEvenement::Carte;
        } else if (topic == "tvm/hardware/selection") {
            evenement.type = TypeEvenement::Selection;
            evenement.destination = donnees.value("destination", "");
        } else if (topic == "tvm/hardware/panne") {
            evenement.type = TypeEvenement::Panne;
            evenement.typePanne = donnees.value("type", "");
        } else {
            return; // topic non pertinent, ignoré
        }

        machine_.traiter(evenement);
    } catch (const json::parse_error& e) {
        std::cerr << "[MqttClient] Payload JSON invalide sur " << topic << " : " << e.what() << '\n';
    }
}

void MqttClient::publier(const std::string& topic, const std::string& payloadJson) {
    try {
        auto message = mqtt::make_message(topic, payloadJson);
        message->set_qos(1);
        client_->publish(message)->wait_for(std::chrono::seconds(2));
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttClient] Échec de publication sur " << topic << " : " << e.what() << '\n';
    }
}

} // namespace tvm::core
