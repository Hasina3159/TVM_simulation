#pragma once

#include <string>

namespace tvm::core {

enum class TypeEvenement {
    Piece,
    Carte,
    Selection,
    Panne,
    TimeoutInactivite
};

/// Événement métier, construit à partir d'un message MQTT reçu par le core.
struct Evenement {
    TypeEvenement type;
    long montant = 0;              // pour TypeEvenement::Piece
    std::string destination;       // pour TypeEvenement::Selection
    std::string typePanne;         // pour TypeEvenement::Panne
};

} // namespace tvm::core
