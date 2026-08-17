#include <gtest/gtest.h>

#include "ConfigManager.hpp"
#include "Evenement.hpp"
#include "MachineEtats.hpp"

using namespace tvm::core;

namespace {

// Fixture : force des valeurs de config déterministes pour chaque test,
// indépendamment de l'ordre d'exécution (le Singleton est partagé).
class MachineEtatsTest : public ::testing::Test {
protected:
    void SetUp() override {
        ConfigManager::instance().definirMontantMinimumRequis(500);
        ConfigManager::instance().definirTimeoutInactivite(10);
    }
};

} // namespace

TEST_F(MachineEtatsTest, EtatInitialEstIdle) {
    MachineEtats machine;
    EXPECT_EQ(machine.etatCourant(), "Idle");
}

TEST_F(MachineEtatsTest, SelectionDepuisIdleTransitionneVersSelectionDestination) {
    MachineEtats machine;
    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});
    EXPECT_EQ(machine.etatCourant(), "SelectionDestination");
}

TEST_F(MachineEtatsTest, PieceIgnoreeDepuisIdle) {
    MachineEtats machine;
    machine.traiter(Evenement{TypeEvenement::Piece, 500});
    // Idle ignore une pièce insérée hors contexte : aucune transition.
    EXPECT_EQ(machine.etatCourant(), "Idle");
}

TEST_F(MachineEtatsTest, ParcoursCompletJusquaTermineEtRetourIdle) {
    MachineEtats machine;

    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});
    EXPECT_EQ(machine.etatCourant(), "SelectionDestination");

    machine.traiter(Evenement{TypeEvenement::Piece, 300});
    EXPECT_EQ(machine.etatCourant(), "Paiement");

    // Montant encore insuffisant (300 < 500) : on reste en Paiement.
    machine.traiter(Evenement{TypeEvenement::Piece, 100});
    EXPECT_EQ(machine.etatCourant(), "Paiement");

    // Montant désormais suffisant (300 + 100 + 200 = 600 >= 500).
    machine.traiter(Evenement{TypeEvenement::Piece, 200});
    EXPECT_EQ(machine.etatCourant(), "Impression");

    // N'importe quel événement neutre fait progresser vers Terminé (cf. simplification de démo).
    machine.traiter(Evenement{TypeEvenement::Carte});
    EXPECT_EQ(machine.etatCourant(), "Termine");

    // Terminé retourne systématiquement à Idle au prochain événement.
    machine.traiter(Evenement{TypeEvenement::Carte});
    EXPECT_EQ(machine.etatCourant(), "Idle");
}

TEST_F(MachineEtatsTest, PanneDepuisNimporteQuelEtatTransitionneVersErreur) {
    MachineEtats machine;
    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});
    machine.traiter(Evenement{TypeEvenement::Piece, 300});
    EXPECT_EQ(machine.etatCourant(), "Paiement");

    Evenement panne{TypeEvenement::Panne};
    panne.typePanne = "bourrage_papier";
    machine.traiter(panne);

    EXPECT_EQ(machine.etatCourant(), "Erreur");
}

TEST_F(MachineEtatsTest, ErreurRetourneVersIdleApresAcquittement) {
    MachineEtats machine;
    Evenement panne{TypeEvenement::Panne};
    panne.typePanne = "capteur_defaillant";
    machine.traiter(panne);
    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});
    EXPECT_EQ(machine.etatCourant(), "Erreur");

    machine.traiter(Evenement{TypeEvenement::Carte}); // "acquittement" simplifié
    EXPECT_EQ(machine.etatCourant(), "Idle");
}

TEST_F(MachineEtatsTest, TimeoutDInactiviteRameneAIdleDepuisSelectionDestination) {
    MachineEtats machine;
    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});
    EXPECT_EQ(machine.etatCourant(), "SelectionDestination");

    machine.verifierTimeout(ConfigManager::instance().timeoutInactiviteSecondes());
    EXPECT_EQ(machine.etatCourant(), "Idle");
}

TEST_F(MachineEtatsTest, TimeoutNAPasDEffetTantQueLeSeuilNEstPasAtteint) {
    MachineEtats machine;
    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});

    machine.verifierTimeout(ConfigManager::instance().timeoutInactiviteSecondes() - 1);
    EXPECT_EQ(machine.etatCourant(), "SelectionDestination");
}

TEST_F(MachineEtatsTest, NotificationObservateurAChaqueTransition) {
    struct ObservateurTest : IObserver {
        int nombreAppels = 0;
        std::string dernierEtat;
        void surChangementEtat(const std::string&, const std::string& nouvelEtat) override {
            ++nombreAppels;
            dernierEtat = nouvelEtat;
        }
    };

    MachineEtats machine;
    ObservateurTest observateur;
    machine.ajouterObservateur(&observateur);

    machine.traiter(Evenement{TypeEvenement::Selection, 0, "Antananarivo-Tamatave"});

    EXPECT_EQ(observateur.nombreAppels, 1);
    EXPECT_EQ(observateur.dernierEtat, "SelectionDestination");
}
