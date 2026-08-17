# `test_machine_etats.cpp` — Tests unitaires de la state machine

**Fichier :** `tvm-core/tests/test_machine_etats.cpp`
**Framework :** GoogleTest

## Fixture `MachineEtatsTest`

```cpp
class MachineEtatsTest : public ::testing::Test {
protected:
    void SetUp() override {
        ConfigManager::instance().definirMontantMinimumRequis(500);
        ConfigManager::instance().definirTimeoutInactivite(10);
    }
};
```
Réinitialise explicitement la configuration du Singleton **avant chaque test** (`SetUp()` est appelé automatiquement par GoogleTest avant chaque `TEST_F`). Nécessaire car `ConfigManager` est un état global partagé entre tous les tests du même exécutable — sans cette fixture, un test qui modifierait la config pourrait affecter, silencieusement et de façon dépendante de l'ordre d'exécution, un test suivant. C'est directement l'inconvénient du Singleton évoqué dans `ConfigManager.md`, rendu concret ici.

## Tests couvrant les transitions

| Test | Scénario | Vérifie |
|---|---|---|
| `EtatInitialEstIdle` | Construction d'une `MachineEtats` neuve. | L'état initial est bien `"Idle"`. |
| `SelectionDepuisIdleTransitionneVersSelectionDestination` | `Idle` reçoit `Selection`. | Transition vers `"SelectionDestination"`. |
| `PieceIgnoreeDepuisIdle` | `Idle` reçoit `Piece` (hors contexte). | Aucune transition — la machine reste en `"Idle"`. |
| `ParcoursCompletJusquaTermineEtRetourIdle` | Enchaîne `Selection → Piece(300) → Piece(100) → Piece(200) → Carte → Carte`. | Vérifie **chaque** étape intermédiaire : `SelectionDestination`, `Paiement` (300 insuffisant), `Paiement` (400 toujours insuffisant), `Impression` (600 ≥ 500), `Termine`, puis retour à `Idle`. Le test le plus complet du fichier — couvre tout le chemin "heureux" du diagramme du cahier des charges. |
| `PanneDepuisNimporteQuelEtatTransitionneVersErreur` | Panne pendant `Paiement`. | Transition vers `"Erreur"`, illustrant la branche transverse du diagramme. |
| `ErreurRetourneVersIdleApresAcquittement` | Panne depuis `Idle`, puis un événement "neutre" (`Carte`) pendant `Erreur`. | Retour à `"Idle"` — valide la simplification volontaire de `EtatErreur` (tout événement = acquittement). |
| `TimeoutDInactiviteRameneAIdleDepuisSelectionDestination` | `verifierTimeout()` avec exactement le seuil configuré. | Retour à `"Idle"` — utilise `ConfigManager::instance().timeoutInactiviteSecondes()` plutôt qu'une valeur codée en dur, pour rester cohérent même si la fixture change ce seuil. |
| `TimeoutNAPasDEffetTantQueLeSeuilNEstPasAtteint` | `verifierTimeout()` avec `seuil - 1`. | Aucune transition — teste explicitement la **frontière** (borne exacte non atteinte), complément indispensable du test précédent (borne atteinte). |
| `NotificationObservateurAChaqueTransition` | Un `ObservateurTest` local (struct anonyme implémentant `IObserver`) enregistré sur la machine. | L'observateur est notifié exactement une fois, avec le nom du nouvel état attendu — valide le mécanisme Observer indépendamment de `Logger`/`MqttClient`. |

## Ce qui n'est pas testé ici
`MqttClient` (parsing JSON, callbacks Paho, connexion réseau) n'est testé par aucun test unitaire de ce fichier — il n'existe pas d'équivalent au `FakePublisher` du `hardware-simulator` pour `tvm-core`. C'est une limite assumée du projet : la logique de state machine, la partie la plus riche en règles métier, est intégralement couverte ; la couche d'intégration MQTT ne l'est que par les tests d'intégration manuels décrits dans le plan de tests du cahier des charges (`mosquitto_sub` + observation du frontend).

## Relations avec le reste du projet
Compilé en un exécutable séparé (`tvm_core_tests`) qui lie `tvm_core_lib` (voir `CMakeLists.md`) — inclut donc tout le code de `tvm-core` sauf `main.cpp`, y compris `MqttClient.cpp` (compilé mais dont les classes ne sont pas exercées par ces tests).
