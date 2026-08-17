#pragma once

#include <mqtt/async_client.h>
#include <memory>
#include <mutex>
#include <string>

#include "IPublisher.hpp"

namespace tvm::hardware {

/**
 * @brief Encapsule la connexion MQTT (RAII) utilisée par tous les capteurs
 *        pour publier leurs événements.
 *
 * La connexion est établie dans le constructeur et proprement fermée dans
 * le destructeur : durée de vie de la ressource réseau liée à la durée de
 * vie de l'objet (principe RAII).
 */
class MqttPublisher final : public IPublisher {
public:
    MqttPublisher(const std::string& host, int port, const std::string& clientId);
    ~MqttPublisher() override;

    MqttPublisher(const MqttPublisher&) = delete;
    MqttPublisher& operator=(const MqttPublisher&) = delete;

    /// Publie un payload JSON sur le topic donné. Thread-safe.
    void publier(const std::string& topic, const std::string& payloadJson) override;

private:
    std::unique_ptr<mqtt::async_client> client_;
    std::mutex mutexPublication_;
};

} // namespace tvm::hardware
