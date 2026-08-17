# `Dockerfile` — Image du module `hardware-simulator`

**Fichier :** `hardware-simulator/Dockerfile`

## Stratégie : build multi-stage

### Stage 1 — `builder` (image lourde, jetée après le build)
```dockerfile
FROM ubuntu:22.04 AS builder
RUN apt-get install -y build-essential cmake git libssl-dev ca-certificates
```
Installe la chaîne de compilation complète (compilateur, CMake, Git, OpenSSL pour le support TLS de Paho).

**Compilation de Paho MQTT C** (dépendance bas niveau de Paho MQTT C++) :
```dockerfile
RUN git clone --branch v1.3.13 --depth 1 https://github.com/eclipse/paho.mqtt.c.git /tmp/paho.mqtt.c \
    && cmake -S /tmp/paho.mqtt.c -B /tmp/paho.mqtt.c/build -DPAHO_WITH_SSL=ON -DPAHO_BUILD_STATIC=ON -DPAHO_ENABLE_TESTING=OFF \
    && cmake --build /tmp/paho.mqtt.c/build --target install -j"$(nproc)"
```
`--depth 1` : clone superficiel (un seul commit), plus rapide et plus léger que l'historique complet. `PAHO_BUILD_STATIC=ON` : produit aussi les bibliothèques statiques, pas seulement les `.so`.

**Compilation de Paho MQTT C++** (dépend de la précédente, déjà installée dans `/usr/local`) : même logique.

**Compilation du projet lui-même** :
```dockerfile
COPY CMakeLists.txt ./
COPY include ./include
COPY src ./src
COPY tests ./tests
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build -j"$(nproc)"
```
Les `COPY` sont volontairement fins (fichier par fichier / dossier par dossier plutôt que `COPY . .`) : si seul le code source change entre deux builds (pas les dépendances Paho), Docker peut réutiliser le cache des étapes précédentes (compilation de Paho) et ne recompiler que ce qui a changé.

### Stage 2 — `runtime` (image finale, légère)
```dockerfile
FROM ubuntu:22.04 AS runtime
RUN apt-get install -y libssl3
COPY --from=builder /usr/local/lib/ /usr/local/lib/
COPY --from=builder /app/build/hardware_simulator /usr/local/bin/hardware_simulator
RUN ldconfig
ENTRYPOINT ["/usr/local/bin/hardware_simulator"]
```
Ne conserve que :
- `libssl3` (bibliothèque partagée runtime, pas les headers de développement `libssl-dev`)
- les bibliothèques partagées Paho compilées (`--from=builder` recopie uniquement ce dossier, pas toute l'image `builder`)
- le binaire final

**Bénéfice** : l'image finale ne contient ni compilateur, ni sources Git de Paho, ni outils de build — réduit fortement la taille de l'image et la surface d'attaque en production.

## Variables d'environnement par défaut
```dockerfile
ENV MQTT_BROKER_HOST=mqtt-broker
ENV MQTT_BROKER_PORT=1883
ENV EVENT_INTERVAL_MS=4000
```
Surchargées par `docker-compose.yml` (mêmes noms, mêmes valeurs dans ce projet — redondance volontaire pour que l'image reste utilisable seule, hors Compose, avec des valeurs sensées par défaut).

## Relations avec le reste du projet
Structure quasi identique à `tvm-core/Dockerfile` (voir `../tvm-core/Dockerfile.md`) — les deux modules C++ partagent la même dépendance Paho MQTT C++ et la même stratégie multi-stage.
