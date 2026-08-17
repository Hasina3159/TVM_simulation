# `test_capteurs.cpp` — Tests unitaires du module `hardware-simulator`

**Fichier :** `hardware-simulator/tests/test_capteurs.cpp`
**Framework :** GoogleTest (récupéré via `FetchContent`, voir `CMakeLists.md`)

## `FakePublisher` — double de test (Test Double)

```cpp
class FakePublisher final : public IPublisher {
public:
    struct Message { std::string topic; std::string payload; };
    void publier(const std::string& topic, const std::string& payloadJson) override {
        messages.push_back({topic, payloadJson});
    }
    std::vector<Message> messages;
};
```
Implémente `IPublisher` en capturant chaque publication dans un `std::vector` en mémoire, au lieu d'ouvrir une connexion réseau réelle. C'est ce qui rend les capteurs testables sans dépendre d'un broker Mosquitto — bénéfice direct de l'introduction de `IPublisher` (voir `IPublisher.md`).

## Tests par capteur

| Test | Ce qui est vérifié |
|---|---|
| `CapteurPiece.PublieUnMontantEtAlimenteLaCaisse` | Le payload contient `"montant"` et `"MGA"` ; la caisse partagée est incrémentée ; le topic est correct. |
| `CapteurCarte.PublieUnIdentifiantDeCarteIncremental` | Deux appels successifs à `genererPayload()` produisent `CARD-1` puis `CARD-2` (comportement stateful du compteur interne). |
| `CapteurSelection.PublieUneDestinationValide` | Le payload contient `"destination"` et une valeur du préfixe attendu. |
| `CapteurPanne.PayloadContientToujoursUnChampType` | Le champ `"type"` est toujours présent, panne réelle ou non. |
| `CapteurFactory.CreeLeTypeConcretAttendu` | Chaque `TypeCapteur` produit bien, via la Factory, un objet dont `topic()` correspond au capteur concret attendu — vérifie indirectement le bon fonctionnement du `switch` de la Factory sans exposer les types concrets au test. |
| `CaisseSimulee.AjoutsConcurrentsSontComptesCorrectement` | 8 threads réels effectuant chacun 1000 appels à `ajouterMontant(1)` et `incrementerEvenements()` ; vérifie qu'aucune mise à jour n'est perdue (validation empirique de la synchronisation par mutex/atomic). C'est le seul test qui lance de vrais `std::thread` plutôt que de tester une logique séquentielle. |

## Ce qui n'est pas testé (limite assumée)
`ICapteur::demarrer()` / `arreter()` (le cycle de vie du thread lui-même) n'est pas testé directement — les tests appellent `genererPayload()` et `topic()` en isolation, sans jamais démarrer réellement le thread de simulation. Un test d'intégration manuel (`mosquitto_sub` en ligne de commande, cf. plan de tests du cahier des charges) reste nécessaire pour valider le comportement de bout en bout.

## Relations avec le reste du projet
Compilé en un exécutable séparé (`hardware_simulator_tests`) qui lie `hardware_simulator_lib` (la bibliothèque contenant toute la logique métier, hors `main.cpp`) et `gtest_main`. Exécuté via `ctest` (voir `CMakeLists.md` et le `README.md` racine pour la commande complète).
