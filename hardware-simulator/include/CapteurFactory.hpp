#pragma once

#include <memory>
#include <string>

#include "CaisseSimulee.hpp"
#include "ICapteur.hpp"
#include "IPublisher.hpp"

namespace tvm::hardware {

enum class TypeCapteur {
    Piece,
    Carte,
    Selection,
    Panne
};

/**
 * @brief Fabrique responsable de l'instanciation des capteurs concrets.
 *
 * Découple le code appelant (main.cpp) des classes concrètes de capteurs :
 * il suffit d'ajouter un cas dans creer() pour introduire un nouveau type
 * de capteur, sans modifier le reste du programme (principe ouvert/fermé).
 */
class CapteurFactory {
public:
    static std::unique_ptr<ICapteur> creer(
        TypeCapteur type,
        IPublisher& publisher,
        int intervalleMs,
        CaisseSimulee& caisse);
};

} // namespace tvm::hardware
