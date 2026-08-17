#pragma once

#include <string>

namespace tvm::hardware {

/**
 * @brief Abstraction de la publication d'un message.
 *
 * Permet d'injecter un double de test (FakePublisher) dans les tests
 * unitaires des capteurs, sans dépendre d'un broker MQTT réel.
 */
class IPublisher {
public:
    virtual ~IPublisher() = default;
    virtual void publier(const std::string& topic, const std::string& payloadJson) = 0;
};

} // namespace tvm::hardware
