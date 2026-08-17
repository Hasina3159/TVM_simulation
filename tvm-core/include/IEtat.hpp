#pragma once

#include <memory>
#include <string>

#include "Evenement.hpp"

namespace tvm::core {

class MachineEtats; // forward declaration (dépendance croisée avec les états)

/**
 * @brief Interface abstraite du design pattern State.
 *
 * Chaque état concret de la state machine (Idle, SelectionDestination,
 * Paiement, Impression, Terminé, Erreur) implémente cette interface.
 * traiterEvenement() retourne le prochain état si une transition doit
 * avoir lieu, ou nullptr si l'événement est ignoré dans cet état.
 */
class IEtat {
public:
    virtual ~IEtat() = default;

    /// Nom lisible de l'état, utilisé pour le logging et le topic tvm/core/etat.
    virtual std::string nom() const = 0;

    /**
     * @brief Traite un événement reçu alors que la machine est dans cet état.
     * @return Le nouvel état à adopter, ou nullptr si aucune transition
     *         n'est déclenchée par cet événement dans cet état.
     */
    virtual std::unique_ptr<IEtat> traiterEvenement(MachineEtats& machine,
                                                     const Evenement& evenement) = 0;
};

} // namespace tvm::core
