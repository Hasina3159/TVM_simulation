#include "MachineEtats.hpp"

#include "ConfigManager.hpp"
#include "EtatErreur.hpp"
#include "EtatIdle.hpp"

namespace tvm::core {

MachineEtats::MachineEtats() : etatCourant_(std::make_unique<EtatIdle>()) {}

void MachineEtats::traiter(const Evenement& evenement) {
    secondesInactivite_ = 0; // toute activité réinitialise le compteur de timeout

    std::unique_ptr<IEtat> nouvelEtat = etatCourant_->traiterEvenement(*this, evenement);
    if (nouvelEtat != nullptr) {
        transitionnerVers(std::move(nouvelEtat));
    }
}

void MachineEtats::verifierTimeout(int secondesEcoulees) {
    secondesInactivite_ += secondesEcoulees;

    // Idle n'a pas de notion de timeout : on n'agit que si la machine est
    // "occupée" (Idle traiterait un évènement TimeoutInactivite comme un
    // événement neutre de toute façon, mais on évite le bruit inutile).
    if (etatCourant_->nom() == "Idle") {
        return;
    }

    if (secondesInactivite_ >= ConfigManager::instance().timeoutInactiviteSecondes()) {
        traiter(Evenement{TypeEvenement::TimeoutInactivite});
    }
}

void MachineEtats::transitionnerVers(std::unique_ptr<IEtat> nouvelEtat) {
    const std::string etatPrecedent = etatCourant_->nom();
    etatCourant_ = std::move(nouvelEtat);
    secondesInactivite_ = 0;
    notifierObservateurs(etatPrecedent, etatCourant_->nom());
}

std::string MachineEtats::etatCourant() const {
    return etatCourant_->nom();
}

void MachineEtats::ajouterObservateur(IObserver* observateur) {
    observateurs_.push_back(observateur);
}

void MachineEtats::notifierObservateurs(const std::string& etatPrecedent,
                                         const std::string& nouvelEtat) {
    for (IObserver* observateur : observateurs_) {
        observateur->surChangementEtat(etatPrecedent, nouvelEtat);
    }
}

} // namespace tvm::core
