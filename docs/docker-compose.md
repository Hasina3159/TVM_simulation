# `docker-compose.yml` — Orchestration des 4 conteneurs

**Fichier :** `docker-compose.yml` (racine du dépôt)

## Rôle
Définit et connecte les 4 services du projet sur un réseau Docker dédié, avec leurs dépendances de démarrage, leurs ports exposés et leur configuration par variables d'environnement.

## Les 4 services

```yaml
services:
  mqtt-broker:      # eclipse-mosquitto, ports 1883 (MQTT) et 9001 (WebSocket)
  tvm-core:         # dépend de mqtt-broker
  hardware-simulator: # dépend de mqtt-broker ET tvm-core
  frontend:         # dépend de mqtt-broker, port 8080 → 80
```

## `depends_on` — ordre de démarrage (pas de garantie de disponibilité)

```yaml
hardware-simulator:
  depends_on:
    - mqtt-broker
    - tvm-core
```
`depends_on` garantit uniquement l'**ordre de démarrage des conteneurs** (Docker attend que `mqtt-broker` et `tvm-core` soient lancés avant de lancer `hardware-simulator`) — pas que le broker soit réellement prêt à accepter des connexions à cet instant précis. C'est pourquoi `MqttPublisher` et `MqttClient` configurent tous deux `set_automatic_reconnect(true)` côté Paho : si `hardware-simulator` tente de se connecter avant que Mosquitto ait fini de démarrer, il retentera automatiquement plutôt que d'échouer définitivement.

`hardware-simulator` dépend explicitement de `tvm-core` (en plus du broker) : bien que les deux modules communiquent uniquement via MQTT (pas d'appel direct), cet ordre reflète une intention logique — autant que `tvm-core` soit déjà abonné aux topics matériels avant que `hardware-simulator` ne commence à publier, pour éviter de perdre les tout premiers événements (bien que QoS 1 et la nature répétitive des événements simulés rendent cette perte peu impactante en pratique).

## `restart: unless-stopped`
Présent sur les 3 services backend (`mqtt-broker`, `tvm-core`, `hardware-simulator`) — redémarre automatiquement le conteneur en cas de plantage (ex. `MqttPublisher` qui relance une exception si la connexion initiale échoue définitivement), sauf si l'utilisateur l'a arrêté explicitement (`docker compose stop`).

## Ports exposés sur l'hôte

| Service | Port hôte | Port conteneur | Usage |
|---|---|---|---|
| `mqtt-broker` | 1883 | 1883 | MQTT natif — utile pour déboguer avec `mosquitto_sub`/`mosquitto_pub` depuis l'hôte. |
| `mqtt-broker` | 9001 | 9001 | WebSocket — utilisé par le frontend depuis le navigateur (voir `frontend/mqttClient.md`). |
| `frontend` | 8080 | 80 | Accès HTTP à l'application Vue.js buildée, servie par nginx. |

`tvm-core` et `hardware-simulator` n'exposent **aucun port** : ce sont des services purement backend, sans interface réseau autre que leur connexion sortante vers le broker — aucune raison de les rendre accessibles depuis l'hôte.

## Variables d'environnement

```yaml
tvm-core:
  environment:
    - MQTT_BROKER_HOST=mqtt-broker
    - MQTT_BROKER_PORT=1883
hardware-simulator:
  environment:
    - MQTT_BROKER_HOST=mqtt-broker
    - MQTT_BROKER_PORT=1883
    - EVENT_INTERVAL_MS=4000
```
`MQTT_BROKER_HOST=mqtt-broker` : à l'intérieur du réseau Docker Compose, chaque service est joignable par son **nom de service** comme s'il s'agissait d'un nom d'hôte DNS (résolution DNS interne automatique fournie par Docker) — c'est pourquoi le code C++ (`lireEnv("MQTT_BROKER_HOST", "localhost")`) utilise `mqtt-broker` en conteneur, mais retomberait sur `localhost` par défaut si exécuté hors Docker (ex. tests locaux avec un broker lancé manuellement).

## Réseau dédié

```yaml
networks:
  tvm-network:
    driver: bridge
```
Isole la communication des 4 services dans un réseau bridge dédié, plutôt que le réseau `default` implicite de Docker Compose — bonne pratique explicite, même si dans ce projet un seul groupe de services communique entre eux (pas de séparation en sous-réseaux supplémentaires nécessaire).

## Relations avec le reste du projet
Fichier d'orchestration unique référençant les 4 Dockerfiles (`./mqtt-broker`, `./tvm-core`, `./hardware-simulator`, `./frontend`) et reliant, via les variables d'environnement, la convention de nommage des topics MQTT (définie dans le cahier des charges) au comportement effectif de chaque module au runtime.
