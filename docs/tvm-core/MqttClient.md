# `MqttClient.hpp` / `.cpp` — Pont MQTT bidirectionnel du tvm-core

**Fichiers :** `tvm-core/include/MqttClient.hpp`, `tvm-core/src/MqttClient.cpp`
**Namespace :** `tvm::core`
**Implémente :** `IObserver` **et** `mqtt::callback` (héritage multiple)

## Rôle
Composant le plus riche du projet : à la fois **consommateur** MQTT (abonné à `tvm/hardware/#`, convertit les messages reçus en `Evenement` pour la state machine) et **producteur** MQTT (observateur de `MachineEtats`, publie l'état courant et les logs pour le frontend).

```cpp
class MqttClient final : public IObserver, public mqtt::callback {
public:
    MqttClient(const std::string& host, int port, const std::string& clientId, MachineEtats& machine);
    ~MqttClient() override;
    void demarrer();
    void surChangementEtat(const std::string& etatPrecedent, const std::string& nouvelEtat) override;
    void message_arrived(mqtt::const_message_ptr msg) override;
    void connection_lost(const std::string& cause) override;
private:
    void traiterMessageHardware(const std::string& topic, const std::string& payload);
    void publier(const std::string& topic, const std::string& payloadJson);
    std::unique_ptr<mqtt::async_client> client_;
    MachineEtats& machine_;
};
```

## Pourquoi un **héritage multiple** (`IObserver` + `mqtt::callback`)

Ce sont deux rôles indépendants portés par la même classe :
- `IObserver` : rôle **côté sortie**, `MqttClient` est notifié par `MachineEtats` (le sujet observé).
- `mqtt::callback` (interface fournie par la bibliothèque Paho) : rôle **côté entrée**, Paho notifie `MqttClient` quand un message arrive ou que la connexion est perdue.

Ces deux interfaces n'ont aucune méthode en commun (pas de risque d'ambiguïté du "problème du diamant"), l'héritage multiple est donc ici un choix simple et sûr pour qu'une seule classe joue les deux rôles à la fois, plutôt que deux petites classes séparées qui devraient se référencer mutuellement.

## Constructeur — RAII + abonnement au callback

```cpp
MqttClient::MqttClient(const std::string& host, int port, const std::string& clientId, MachineEtats& machine)
    : machine_(machine) {
    const std::string serverUri = "tcp://" + host + ":" + std::to_string(port);
    client_ = std::make_unique<mqtt::async_client>(serverUri, clientId);
    client_->set_callback(*this);
    ...
    client_->connect(connOpts)->wait();
}
```
`client_->set_callback(*this)` : enregistre l'objet courant comme récepteur des événements Paho (`message_arrived`, `connection_lost`) — c'est ce qui relie l'héritage de `mqtt::callback` au client réel. Le reste de la logique de connexion (RAII, `clean_session`, `automatic_reconnect`, gestion d'erreur) est identique à `MqttPublisher` (voir `../hardware-simulator/MqttPublisher.md`).

## `void demarrer()`

```cpp
client_->subscribe("tvm/hardware/#", 1)->wait();
```
Abonnement au **wildcard multi-niveaux** `#`, qui capture en une seule souscription les quatre topics `tvm/hardware/piece`, `tvm/hardware/carte`, `tvm/hardware/selection`, `tvm/hardware/panne` — plus simple que quatre abonnements séparés, et automatiquement compatible avec un futur cinquième topic matériel sans modification de ce code (seul `traiterMessageHardware` devrait alors reconnaître le nouveau topic).

## `void surChangementEtat(...)` — le rôle `IObserver`

```cpp
json etatJson; etatJson["etat"] = nouvelEtat; etatJson["timestamp"] = std::time(nullptr);
publier(TOPIC_ETAT, etatJson.dump());

json logJson; logJson["message"] = "Transition " + etatPrecedent + " -> " + nouvelEtat;
publier(TOPIC_LOG, logJson.dump());
```
Utilise **nlohmann::json** pour construire les payloads (contrairement à `hardware-simulator`, qui les construit par concaténation de chaînes) — choix cohérent car `tvm-core` doit aussi **parser** du JSON entrant (`traiterMessageHardware`), donc la dépendance à une bibliothèque JSON est déjà nécessaire ; l'utiliser aussi en écriture évite d'avoir deux approches différentes dans le même module.

## `void message_arrived(mqtt::const_message_ptr msg)` — le rôle `mqtt::callback`

```cpp
void MqttClient::message_arrived(mqtt::const_message_ptr msg) {
    traiterMessageHardware(msg->get_topic(), msg->to_string());
}
```
Simple relais vers `traiterMessageHardware` — appelé par Paho **de manière asynchrone**, depuis un thread interne à la bibliothèque, chaque fois qu'un message arrive sur un topic souscrit.

## `void traiterMessageHardware(const std::string& topic, const std::string& payload)`

```cpp
const json donnees = json::parse(payload);
Evenement evenement;
if (topic == "tvm/hardware/piece") {
    evenement.type = TypeEvenement::Piece;
    evenement.montant = donnees.value("montant", 0);
} else if (topic == "tvm/hardware/carte") {
    evenement.type = TypeEvenement::Carte;
} else if (topic == "tvm/hardware/selection") {
    evenement.type = TypeEvenement::Selection;
    evenement.destination = donnees.value("destination", "");
} else if (topic == "tvm/hardware/panne") {
    evenement.type = TypeEvenement::Panne;
    evenement.typePanne = donnees.value("type", "");
} else {
    return;
}
machine_.traiter(evenement);
```
- **Frontière de traduction** du projet : c'est le seul endroit où un message MQTT brut (JSON, texte) est converti en `Evenement` fortement typé consommé par la state machine — `MachineEtats` et les états concrets n'ont eux-mêmes aucune notion de MQTT ou de JSON (découplage net entre la couche transport et la couche métier).
- `donnees.value("montant", 0)` : accès avec valeur par défaut si la clé est absente — plus robuste qu'un accès direct `donnees["montant"]` qui lèverait une exception sur un payload malformé.
- `catch (const json::parse_error&)` (dans le `try` englobant, non montré ici) : un payload JSON invalide est journalisé sur `stderr` sans faire planter le programme — la boucle événementielle de Paho continue de fonctionner pour les messages suivants.

## `void connection_lost(const std::string& cause)`
Journalise simplement la perte de connexion sur `stderr`. La reconnexion elle-même est gérée automatiquement par Paho (`set_automatic_reconnect(true)`), ce callback est purement informatif.

## Relations avec le reste du projet
Seul point de contact entre `tvm-core` et le réseau MQTT. Reçoit les événements de `hardware-simulator` (indirectement, via le broker), et alimente le frontend Vue.js (indirectement aussi) en publiant `tvm/core/etat` et `tvm/core/log`. Enregistré comme second observateur de `MachineEtats` dans `main.cpp` (après `Logger`).
