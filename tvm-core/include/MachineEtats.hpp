#pragma once

#include <memory>
#include <string>
#include <vector>

#include "Evenement.hpp"
#include "IEtat.hpp"
#include "IObserver.hpp"

namespace tvm::core {

/**
 * @brief Contexte du design pattern State et sujet du design pattern Observer.
 *
 * Possède l'état courant via un unique_ptr (possession exclusive, aucun
 * partage nécessaire) et notifie ses observateurs à chaque transition.
 *
 * Règles métier appliquées ici (et non dans chaque état) :
 *  - montant minimum requis avant de pouvoir passer en Paiement -> Impression
 *  - timeout d'inactivité géré par appel périodique de verifierTimeout()
 */
class MachineEtats {
public:
    MachineEtats();

    /// Fait transiter la machine selon l'événement reçu (délègue à l'état courant).
    void traiter(const Evenement& evenement);

    /// À appeler périodiquement (ex. toutes les secondes) pour détecter l'inactivité.
    void verifierTimeout(int secondesEcoulees);

    /// Force explicitement une transition (utilisé par les états concrets).
    void transitionnerVers(std::unique_ptr<IEtat> nouvelEtat);

    std::string etatCourant() const;
    long montantAccumule() const { return montantAccumule_; }
    void accumulerMontant(long montant) { montantAccumule_ += montant; }
    void reinitialiserMontant() { montantAccumule_ = 0; }

    void ajouterObservateur(IObserver* observateur);

private:
    void notifierObservateurs(const std::string& etatPrecedent, const std::string& nouvelEtat);

    std::unique_ptr<IEtat> etatCourant_;
    std::vector<IObserver*> observateurs_;
    long montantAccumule_ = 0;
    int secondesInactivite_ = 0;
};

} // namespace tvm::core
