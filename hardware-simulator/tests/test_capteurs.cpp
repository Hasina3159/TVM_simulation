#include <gtest/gtest.h>

#include <thread>
#include <vector>

#include "CaisseSimulee.hpp"
#include "CapteurCarte.hpp"
#include "CapteurFactory.hpp"
#include "CapteurPanne.hpp"
#include "CapteurPiece.hpp"
#include "CapteurSelection.hpp"
#include "IPublisher.hpp"

using namespace tvm::hardware;

namespace {

/// Double de test : capture les publications au lieu d'ouvrir une connexion réseau.
class FakePublisher final : public IPublisher {
public:
    struct Message {
        std::string topic;
        std::string payload;
    };

    void publier(const std::string& topic, const std::string& payloadJson) override {
        messages.push_back({topic, payloadJson});
    }

    std::vector<Message> messages;
};

} // namespace

TEST(CapteurPiece, PublieUnMontantEtAlimenteLaCaisse) {
    FakePublisher publisher;
    CaisseSimulee caisse;
    CapteurPiece capteur(publisher, 100, caisse);

    const std::string payload = capteur.genererPayload();

    EXPECT_NE(payload.find("montant"), std::string::npos);
    EXPECT_NE(payload.find("MGA"), std::string::npos);
    EXPECT_GT(caisse.totalCollecte(), 0);
    EXPECT_EQ(caisse.nombreEvenements(), 1);
    EXPECT_EQ(capteur.topic(), "tvm/hardware/piece");
}

TEST(CapteurCarte, PublieUnIdentifiantDeCarteIncremental) {
    FakePublisher publisher;
    CapteurCarte capteur(publisher, 100);

    const std::string premier = capteur.genererPayload();
    const std::string second = capteur.genererPayload();

    EXPECT_NE(premier.find("CARD-1"), std::string::npos);
    EXPECT_NE(second.find("CARD-2"), std::string::npos);
    EXPECT_EQ(capteur.topic(), "tvm/hardware/carte");
}

TEST(CapteurSelection, PublieUneDestinationValide) {
    FakePublisher publisher;
    CapteurSelection capteur(publisher, 100);

    const std::string payload = capteur.genererPayload();

    EXPECT_NE(payload.find("destination"), std::string::npos);
    EXPECT_NE(payload.find("Antananarivo-"), std::string::npos);
}

TEST(CapteurPanne, PayloadContientToujoursUnChampType) {
    FakePublisher publisher;
    CapteurPanne capteur(publisher, 100);

    const std::string payload = capteur.genererPayload();

    EXPECT_NE(payload.find(R"("type":")"), std::string::npos);
}

TEST(CapteurFactory, CreeLeTypeConcretAttendu) {
    FakePublisher publisher;
    CaisseSimulee caisse;

    auto piece = CapteurFactory::creer(TypeCapteur::Piece, publisher, 100, caisse);
    auto carte = CapteurFactory::creer(TypeCapteur::Carte, publisher, 100, caisse);
    auto selection = CapteurFactory::creer(TypeCapteur::Selection, publisher, 100, caisse);
    auto panne = CapteurFactory::creer(TypeCapteur::Panne, publisher, 100, caisse);

    EXPECT_EQ(piece->topic(), "tvm/hardware/piece");
    EXPECT_EQ(carte->topic(), "tvm/hardware/carte");
    EXPECT_EQ(selection->topic(), "tvm/hardware/selection");
    EXPECT_EQ(panne->topic(), "tvm/hardware/panne");
}

TEST(CaisseSimulee, AjoutsConcurrentsSontComptesCorrectement) {
    CaisseSimulee caisse;
    constexpr int nbThreads = 8;
    constexpr int nbAjoutsParThread = 1000;

    std::vector<std::thread> threads;
    for (int i = 0; i < nbThreads; ++i) {
        threads.emplace_back([&caisse]() {
            for (int j = 0; j < nbAjoutsParThread; ++j) {
                caisse.ajouterMontant(1);
                caisse.incrementerEvenements();
            }
        });
    }
    for (auto& t : threads) {
        t.join();
    }

    EXPECT_EQ(caisse.totalCollecte(), nbThreads * nbAjoutsParThread);
    EXPECT_EQ(caisse.nombreEvenements(), nbThreads * nbAjoutsParThread);
}
