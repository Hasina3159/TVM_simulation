# ARCHITECTURE.md — Vue d'ensemble et relations entre tous les fichiers

Ce document complète le `README.md` racine : il explique **comment chaque fichier du projet interagit avec les autres**, du message MQTT le plus bas niveau jusqu'à l'affichage dans le navigateur. Pour le détail de chaque fichier pris individuellement (chaque fonction, chaque pattern), voir les fichiers correspondants dans `docs/<module>/<Nom>.md`.

---

## 1. Vue d'ensemble en une image

```
                    ┌─────────────────────────────────────────────────────────┐
                    │                    mqtt-broker (Mosquitto)                │
                    │   1883 : MQTT natif        9001 : MQTT over WebSocket     │
                    └──────────┬───────────────────────────┬────────────────────┘
                               │                            │
              tvm/hardware/*  │  tvm/core/*                 │ tous les topics
              (pub/sub)       │  (pub/sub)                  │ (pub/sub)
                               │                            │
      ┌────────────────────┐  │  ┌──────────────────┐      │  ┌──────────────────┐
      │ hardware-simulator │──┴──│     tvm-core       │──────│     frontend       │
      │      (C++17)       │     │      (C++17)        │      │    (Vue.js 3)      │
      └────────────────────┘     └──────────────────┘      └──────────────────┘
```

Aucun de ces trois services applicatifs ne communique **directement** avec un autre : tout passe par le broker MQTT, via des topics dont la convention est fixée une fois pour toutes (section 4.2 du cahier des charges, reprise dans le `README.md`). C'est ce découplage total qui permet, par exemple, au frontend de simuler un événement manuellement (`App.vue` → `mqttClient.js` → broker) exactement comme si `hardware-simulator` l'avait généré — `tvm-core` ne peut pas distinguer les deux origines.

---

## 2. Le chemin d'un événement, fichier par fichier

Prenons le scénario complet : un usager insère une pièce suffisante pour valider un paiement déjà en cours.

1. **`hardware-simulator/src/main.cpp`** a instancié un `CapteurPiece` via `CapteurFactory::creer()` (`hardware-simulator/include/CapteurFactory.hpp` + `.cpp`) et appelé `capteur->demarrer()` (`ICapteur::demarrer`, dans `ICapteur.hpp`).

2. Dans son propre thread, `CapteurPiece::genererPayload()` (`CapteurPiece.hpp`/`.cpp`) construit un JSON `{"montant": ..., "devise": "MGA"}` et met à jour `CaisseSimulee` (`CaisseSimulee.hpp`/`.cpp`, protégée par mutex).

3. `ICapteur::boucle()` (privée, dans `ICapteur.hpp`) transmet ce payload à `publisher_.publier(topic(), payload)` — `publisher_` est en réalité une instance de `MqttPublisher` (`MqttPublisher.hpp`/`.cpp`), référencée via l'abstraction `IPublisher` (`IPublisher.hpp`).

4. `MqttPublisher::publier()` envoie le message sur le topic `tvm/hardware/piece`, via Paho MQTT C++, vers **`mqtt-broker/mosquitto.conf`** (listener 1883).

5. Le broker route ce message vers tous les abonnés du topic (ou d'un wildcard qui le couvre). Côté `tvm-core`, c'est **`tvm-core/include/MqttClient.hpp`** / **`.cpp`** qui a souscrit à `tvm/hardware/#` dans `MqttClient::demarrer()`.

6. Paho invoque, depuis son propre thread interne, `MqttClient::message_arrived()` (implémentation de l'interface `mqtt::callback` — héritage multiple avec `IObserver`, voir `MqttClient.md`).

7. `MqttClient::traiterMessageHardware()` parse le JSON (via `nlohmann::json`) et construit un `Evenement{TypeEvenement::Piece, montant}` (`tvm-core/include/Evenement.hpp`).

8. `machine_.traiter(evenement)` est appelé sur l'instance de **`MachineEtats`** (`MachineEtats.hpp`/`.cpp`), construite et détenue par **`tvm-core/src/main.cpp`**.

9. `MachineEtats::traiter()` délègue à `etatCourant_->traiterEvenement(*this, evenement)`. Si la machine était dans `EtatPaiement` (`EtatPaiement.hpp`/`.cpp`), celui-ci appelle `machine.accumulerMontant(evenement.montant)`, compare le total à `ConfigManager::instance().montantMinimumRequis()` (`ConfigManager.hpp`, Singleton), et — si le seuil est atteint — retourne un nouvel `EtatImpression` (`EtatImpression.hpp`/`.cpp`).

10. `MachineEtats::transitionnerVers()` remplace `etatCourant_` et appelle `notifierObservateurs()`, qui parcourt la liste `observateurs_` (`std::vector<IObserver*>`) enregistrée par `main.cpp`.

11. **`Logger`** (`Logger.hpp`/`.cpp`), premier observateur enregistré, journalise la transition sur stdout.

12. **`MqttClient`**, second observateur (même classe qu'à l'étape 6, mais côté rôle `IObserver` cette fois), publie `{"etat": "Impression", ...}` sur `tvm/core/etat` et un message sur `tvm/core/log`, de retour vers **`mqtt-broker`**.

13. Le broker route ces messages vers le listener WebSocket (port 9001), auquel le navigateur est connecté via **`frontend/src/mqttClient.js`** (fonction `creerClientMqtt`, abonnée à `tvm/core/etat` et `tvm/core/log`).

14. `mqtt.js` déclenche l'événement `"message"`, capté par le callback passé depuis **`frontend/src/App.vue`** — `surMessageMqtt()` met à jour le `ref` réactif `etatCourant`, ce qui déclenche automatiquement (mécanisme réactif de Vue) le rafraîchissement du `<template>` : le message affiché passe de *"Paiement en cours..."* à *"Impression de votre titre..."* (table `MESSAGES_PAR_ETAT`).

Ce trajet traverse **12 fichiers sources** répartis sur 3 langages (C++, JSON sur le fil, JavaScript/Vue) sans qu'aucun de ces fichiers ne connaisse l'existence de plus d'un "voisin" direct dans la chaîne — c'est la conséquence directe de l'architecture pub/sub choisie.

---

## 3. Qui dépend de qui, à la compilation

### `hardware-simulator/` (graphe de dépendances internes)

```
main.cpp
  └─▶ CapteurFactory (.hpp/.cpp)
        ├─▶ CapteurPiece (.hpp/.cpp) ──▶ CaisseSimulee (.hpp/.cpp)
        ├─▶ CapteurCarte (.hpp/.cpp)
        ├─▶ CapteurSelection (.hpp/.cpp)
        └─▶ CapteurPanne (.hpp/.cpp)
              (les 4 héritent de) ICapteur.hpp ──▶ IPublisher.hpp
main.cpp ─▶ MqttPublisher (.hpp/.cpp) ──▶ (implémente) IPublisher.hpp
```
`main.cpp` est le seul fichier à connaître à la fois `MqttPublisher` (implémentation concrète) et `CapteurFactory` — tous les capteurs, eux, ne connaissent que l'abstraction `IPublisher`. C'est ce qui permet à `tests/test_capteurs.cpp` de substituer un `FakePublisher` sans toucher au code des capteurs.

### `tvm-core/` (graphe de dépendances internes)

```
main.cpp
  ├─▶ ConfigManager.hpp (Singleton, consulté aussi par EtatPaiement.cpp et MachineEtats.cpp)
  ├─▶ MachineEtats (.hpp/.cpp) ──▶ IEtat.hpp ──▶ (implémenté par) EtatIdle, EtatSelectionDestination,
  │                                              EtatPaiement, EtatImpression, EtatTermine, EtatErreur
  │                              ──▶ IObserver.hpp ──▶ (implémenté par) Logger, MqttClient
  ├─▶ Logger (.hpp/.cpp)
  └─▶ MqttClient (.hpp/.cpp) ──▶ Evenement.hpp, MachineEtats.hpp
                              ──▶ (hérite de) IObserver.hpp ET mqtt::callback (Paho)
```
Chaque état concret (`EtatIdle.cpp`, etc.) inclut `MachineEtats.hpp` pour pouvoir agir sur le contexte (`accumulerMontant`, `reinitialiserMontant`), et inclut les headers des autres états vers lesquels il peut transitionner (ex. `EtatIdle.cpp` inclut `EtatSelectionDestination.hpp` et `EtatErreur.hpp`) — un couplage direct entre états concrets, inhérent au pattern State tel qu'implémenté ici (chaque état doit savoir construire son successeur).

### `frontend/`

```
index.html ─▶ main.js ─▶ App.vue ─▶ mqttClient.js ─▶ (bibliothèque) mqtt.js
```
Chaîne linéaire, sans cycle — le frontend est le module le plus simple du point de vue du graphe de dépendances internes.

---

## 4. Les design patterns, vus comme un tout

| Pattern | Fichiers concernés | Ce qu'il découple |
|---|---|---|
| **State** | `IEtat.hpp` + les 6 états concrets + `MachineEtats.hpp/.cpp` | Le "quoi faire selon l'état" (dans chaque état) du "quand changer d'état" (dans `MachineEtats`). |
| **Observer** | `IObserver.hpp`, `Logger.hpp/.cpp`, `MqttClient.hpp/.cpp`, `MachineEtats.hpp/.cpp` | La state machine (qui produit des transitions) de ce qui en est fait (logging, publication MQTT) — `MachineEtats` ne connaît que l'interface, jamais `Logger` ou `MqttClient` directement. |
| **Singleton** | `ConfigManager.hpp` | La configuration métier (montant minimum, timeout) de tout mécanisme d'injection explicite — au prix d'un couplage global assumé (voir `ConfigManager.md`). |
| **Factory** | `CapteurFactory.hpp/.cpp` | Le code appelant (`main.cpp` de `hardware-simulator`) des classes concrètes de capteurs. |
| **RAII** | `MqttPublisher.hpp/.cpp`, `MqttClient.hpp/.cpp` | La gestion du cycle de vie d'une connexion réseau de tout risque d'oubli de fermeture explicite. |
| **Dependency Inversion** (interfaces `IPublisher`, `IObserver`) | `IPublisher.hpp` + `FakePublisher` (test), `IObserver.hpp` + les deux observateurs | Le code métier de ses dépendances concrètes — bénéfice concret : testabilité (`FakePublisher`) et extensibilité (ajouter un 3e observateur sans toucher `MachineEtats`). |
| **Template Method** | `ICapteur.hpp` | L'algorithme invariant (boucle de thread) des parties variables (génération du topic/payload) — chaque capteur concret ne réimplémente jamais la boucle elle-même. |

---

## 5. Ce que chaque `Dockerfile` construit, et comment `docker-compose.yml` les relie

```
docker-compose.yml
  ├─▶ mqtt-broker/Dockerfile ──▶ eclipse-mosquitto:2.0 + mosquitto.conf
  ├─▶ tvm-core/Dockerfile ──▶ (stage builder : compile Paho + le binaire) ──▶ (stage runtime : binaire seul)
  ├─▶ hardware-simulator/Dockerfile ──▶ (même stratégie que tvm-core)
  └─▶ frontend/Dockerfile ──▶ (stage builder : npm + vite build) ──▶ (stage runtime : nginx + fichiers statiques)
```
Les 4 services démarrent dans un ordre partiellement contraint par `depends_on` (`mqtt-broker` avant tout le reste, `tvm-core` avant `hardware-simulator`), mais communiquent **uniquement** au runtime, via le réseau `tvm-network` et les topics MQTT — aucune dépendance de build entre les 4 Dockerfiles (ils peuvent être construits dans n'importe quel ordre, voire en parallèle par `docker compose build`).

---

## 6. Ce qui est testé, et par quoi

| Fichier de test | Ce qu'il couvre | Ce qu'il ne couvre pas |
|---|---|---|
| `hardware-simulator/tests/test_capteurs.cpp` | Logique de génération de payload de chaque capteur, la Factory, la synchronisation de `CaisseSimulee` sous charge réelle (8 threads). | Le cycle de vie réel du thread (`ICapteur::demarrer`/`arreter`), la connexion MQTT réelle (remplacée par `FakePublisher`). |
| `tvm-core/tests/test_machine_etats.cpp` | Toutes les transitions valides/invalides de la state machine, le timeout, la notification des observateurs. | `MqttClient` (parsing JSON, callbacks Paho) — aucun test unitaire ne l'exerce directement. |
| *(aucun test automatisé)* | `frontend/`, `mqtt-broker/`, l'intégration bout-en-bout des 4 services. | Couverts uniquement par les tests d'intégration manuels décrits dans le `README.md` (`mosquitto_sub` + observation du frontend), conformément au plan de tests du cahier des charges. |

---

## 7. Pour aller plus loin

- Pour le détail complet d'un fichier précis (chaque méthode expliquée), consulter `docs/<module>/<NomDuFichier>.md`.
- Pour les instructions de lancement et les limites connues du projet, consulter le `README.md` à la racine.
- Pour les exigences fonctionnelles et techniques d'origine, consulter `CDC_Projet_TVM_Simulateur.md`.
