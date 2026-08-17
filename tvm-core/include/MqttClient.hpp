#pragma once

#include <functional>
#include <memory>
#include <mqtt/async_client.h>
#include <mqtt/callback.h>
#include <string>

#include "IObserver.hpp"

namespace tvm::core {

class MachineEtats;

/**
 * @brief Pont entre le broker MQTT et la state machine.
 *
 * - S'abonne aux topics `tvm/hardware/#` et convertit chaque message JSON
 *   reçu en Evenement transmis à la MachineEtats.
 * - Implémente IObserver : à chaque transition de la MachineEtats, publie
 *   le nouvel état sur `tvm/core/etat` et un message de log sur
 *   `tvm/core/log`, pour que le frontend Vue.js les affiche en temps réel.
 */
class MqttClient final : public IObserver, public mqtt::callback {
public:
    MqttClient(const std::string& host, int port, const std::string& clientId,
               MachineEtats& machine);
    ~MqttClient() override;

    MqttClient(const MqttClient&) = delete;
    MqttClient& operator=(const MqttClient&) = delete;

    /// S'abonne aux topics matériels. À appeler après connexion.
    void demarrer();

    // ---- IObserver ----
    void surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) override;

    // ---- mqtt::callback (réception asynchrone des messages) ----
    void message_arrived(mqtt::const_message_ptr msg) override;
    void connection_lost(const std::string& cause) override;

private:
    void traiterMessageHardware(const std::string& topic, const std::string& payload);
    void publier(const std::string& topic, const std::string& payloadJson);

    std::unique_ptr<mqtt::async_client> client_;
    MachineEtats& machine_;
};

} // namespace tvm::core
