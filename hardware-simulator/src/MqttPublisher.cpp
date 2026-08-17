#include "MqttPublisher.hpp"

#include <iostream>

namespace tvm::hardware {

MqttPublisher::MqttPublisher(const std::string& host, int port, const std::string& clientId) {
    const std::string serverUri = "tcp://" + host + ":" + std::to_string(port);
    client_ = std::make_unique<mqtt::async_client>(serverUri, clientId);

    mqtt::connect_options connOpts;
    connOpts.set_clean_session(true);
    connOpts.set_automatic_reconnect(true);

    try {
        client_->connect(connOpts)->wait();
        std::cout << "[MqttPublisher] Connecté à " << serverUri << " (clientId=" << clientId << ")\n";
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttPublisher] Erreur de connexion : " << e.what() << '\n';
        throw;
    }
}

MqttPublisher::~MqttPublisher() {
    if (client_ && client_->is_connected()) {
        try {
            client_->disconnect()->wait();
        } catch (const mqtt::exception&) {
            // Destructeur : on ne relance jamais d'exception.
        }
    }
}

void MqttPublisher::publier(const std::string& topic, const std::string& payloadJson) {
    std::lock_guard<std::mutex> verrou(mutexPublication_);
    try {
        auto message = mqtt::make_message(topic, payloadJson);
        message->set_qos(1);
        client_->publish(message)->wait_for(std::chrono::seconds(2));
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttPublisher] Échec de publication sur " << topic << " : " << e.what() << '\n';
    }
}

} // namespace tvm::hardware
