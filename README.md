# Simulateur TVM (Distributeur Automatique de Titres)

Projet personnel de démonstration technique — préparation entretien C++ (ASTEK / client CONDUENT, projet DAT).

## Architecture

```
┌────────────────────┐        MQTT (1883)        ┌──────────────┐
│ hardware-simulator  │ ─────────────────────────▶│              │
│  (C++17, threads)   │                            │  tvm-core    │
└────────────────────┘                            │ (state       │
                                                    │  machine)    │
┌────────────────────┐   tvm/hardware/#            └──────┬───────┘
│    mqtt-broker      │◀──────────────────────────────────┘
│ (Eclipse Mosquitto) │            publie tvm/core/etat, tvm/core/log
│  1883 (MQTT)         │──────────────────────────────────┐
│  9001 (WebSocket)    │                                   ▼
└─────────┬───────────┘                          ┌──────────────┐
          │ WebSocket (9001)                      │   frontend   │
          └───────────────────────────────────────▶│  (Vue.js 3)  │
                                                    └──────────────┘
```

Quatre conteneurs Docker communiquant sur un réseau Docker Compose dédié :

| Conteneur | Rôle | Technologie |
|---|---|---|
| `hardware-simulator` | Simule les capteurs physiques (pièce, carte, sélection, panne) | C++17, Paho MQTT C++ |
| `tvm-core` | Cœur métier : state machine de vente de titre | C++17, Paho MQTT C++, nlohmann/json |
| `mqtt-broker` | Bus de messages pub/sub | Eclipse Mosquitto |
| `frontend` | Écran utilisateur temps réel | Vue.js 3 + mqtt.js |

## Lancement

```bash
docker compose up --build
```

- Le frontend est accessible sur **http://localhost:8080**
- Le broker MQTT est exposé sur `localhost:1883` (MQTT) et `localhost:9001` (WebSocket)
- Les logs de `tvm-core` et `hardware-simulator` s'affichent dans la console (`docker compose logs -f tvm-core`)

Un scénario complet (sélection → paiement → impression → terminé → retour Idle) est visible en direct, généré automatiquement par `hardware-simulator` toutes les `EVENT_INTERVAL_MS` (4 secondes par défaut), ou déclenchable manuellement via les boutons du frontend.

## Lancer les tests unitaires

```bash
# hardware-simulator
docker compose run --rm hardware-simulator bash -c \
  "cd /app/build && ctest --output-on-failure"

# tvm-core
docker compose run --rm tvm-core bash -c \
  "cd /app/build && ctest --output-on-failure"
```

(Les Dockerfiles de production ne conservent que le binaire final ; pour exécuter les tests il faut cibler le stage `builder`, ex. `docker build --target builder -t tvm-core-builder ./tvm-core` puis lancer un conteneur à partir de cette image.)

## Design patterns et concepts C++ démontrés

| Concept | Où le trouver |
|---|---|
| **State** | `tvm-core/include/IEtat.hpp` + 6 états concrets (`EtatIdle`, `EtatSelectionDestination`, `EtatPaiement`, `EtatImpression`, `EtatTermine`, `EtatErreur`) |
| **Observer** | `tvm-core/include/IObserver.hpp`, notifié par `MachineEtats`, implémenté par `Logger` et `MqttClient` |
| **Singleton** (Meyers, thread-safe) | `tvm-core/include/ConfigManager.hpp` |
| **Factory** | `hardware-simulator/include/CapteurFactory.hpp` |
| **RAII** | `MqttPublisher`, `MqttClient` (connexion/déconnexion liée à la durée de vie de l'objet) |
| **Smart pointers** | `std::unique_ptr<IEtat>` (possession exclusive de l'état courant), `std::make_unique` partout |
| **Concurrence** | `hardware-simulator` : un `std::thread` par capteur, `std::mutex` + `std::atomic` sur `CaisseSimulee` |
| **Interfaces / inversion de dépendance** | `IPublisher` (permet de tester les capteurs sans broker MQTT réel via `FakePublisher`) |
| **`override`, `final`, `const`, référence constante** | Systématique sur les classes concrètes des états et capteurs |

## Limites connues (à mentionner en entretien)

- Aucune authentification ni chiffrement TLS sur le broker MQTT (`mosquitto.conf`) → piste d'amélioration : ACL par topic + TLS + certificats clients.
- Pas de gestion de paiement réelle ni de matériel physique (cf. non-objectifs du cahier des charges).
- Simplifications volontaires dans les transitions d'état (ex. l'état `Impression` progresse vers `Terminé` sur n'importe quel événement neutre, en l'absence d'un vrai capteur d'impression) — à assumer et expliquer à l'oral.
- Pas de déploiement cloud : tout tourne en local via Docker Compose.

## Structure du dépôt

```
tvm-simulator/
├── docker-compose.yml
├── README.md
├── hardware-simulator/     # C++17 — capteurs simulés (Factory, threads, RAII)
├── tvm-core/               # C++17 — state machine (State, Observer, Singleton)
├── mqtt-broker/            # Config Eclipse Mosquitto
└── frontend/               # Vue.js 3 + mqtt.js
```

Voir le cahier des charges complet (`CDC_Projet_TVM_Simulateur.md`) pour le détail des spécifications fonctionnelles et techniques.

## Documentation détaillée

Le dossier `docs/` contient une documentation exhaustive, fichier par fichier :

- **`docs/ARCHITECTURE.md`** — vue d'ensemble : le chemin complet d'un événement à travers tous les fichiers, les graphes de dépendances internes de chaque module, une synthèse des design patterns utilisés, et ce qui est (ou n'est pas) testé automatiquement. **À lire en premier** pour comprendre comment tout s'articule.
- **`docs/hardware-simulator/*.md`**, **`docs/tvm-core/*.md`**, **`docs/frontend/*.md`**, **`docs/mqtt-broker/*.md`**, **`docs/docker-compose.md`** — un fichier Markdown par fichier source, expliquant chaque fonction/méthode, le raisonnement derrière chaque choix de conception, et les relations avec le reste du projet. Utile en préparation d'entretien pour être prêt à justifier chaque ligne de code.
