# `main.cpp` — Point d'entrée de `hardware-simulator`

**Fichier :** `hardware-simulator/src/main.cpp`

## Rôle
Assemble tous les composants du module et démarre la simulation matérielle.

## Fonctions utilitaires locales (namespace anonyme)

```cpp
std::string lireEnv(const char* nom, const std::string& valeurParDefaut);
int lireEnvInt(const char* nom, int valeurParDefaut);
```
Lisent une variable d'environnement (`std::getenv`), avec une valeur par défaut si elle est absente. Placées dans un **namespace anonyme** : leur portée est limitée à ce fichier (équivalent moderne de `static` sur une fonction en C), évitant tout conflit de nom avec d'autres unités de compilation.

## Déroulement de `main()`

1. **Lecture de la configuration** depuis les variables d'environnement (définies dans `docker-compose.yml` / le `Dockerfile`) :
   - `MQTT_BROKER_HOST` (défaut `"localhost"`)
   - `MQTT_BROKER_PORT` (défaut `1883`)
   - `EVENT_INTERVAL_MS` (défaut `4000`)

2. **Construction de `MqttPublisher`** — ouvre la connexion réelle au broker (RAII, voir `MqttPublisher.md`). Si la connexion échoue, l'exception se propage et fait échouer le programme immédiatement (fail-fast, cohérent avec un conteneur qui sera relancé par `restart: unless-stopped` dans `docker-compose.yml`).

3. **Construction de `CaisseSimulee`** — la ressource partagée entre threads de capteurs.

4. **Création des 4 capteurs** via `CapteurFactory::creer()`, stockés dans un `std::vector<std::unique_ptr<ICapteur>>` — possession exclusive et polymorphique, destruction automatique en fin de portée.

5. **Démarrage** de chaque capteur (`capteur->demarrer()`) — lance un thread par capteur.

6. **Boucle de supervision** : toutes les 30 secondes, affiche un résumé (montant cumulé, nombre d'événements) sur stdout — utile pour vérifier visuellement que la simulation tourne (`docker compose logs -f hardware-simulator`).

7. **Code d'arrêt non atteint en fonctionnement normal** : une boucle `for` appelant `capteur->arreter()` sur chaque capteur est présente après la boucle infinie, mais n'est jamais exécutée tant qu'aucun mécanisme d'arrêt (ex. gestionnaire de signal `SIGTERM`) n'est ajouté. Conservée dans le code comme rappel explicite de ce qu'il faudrait faire pour un arrêt propre — point à mentionner comme amélioration possible en entretien.

## Relations avec le reste du projet
Point d'assemblage unique de `hardware-simulator` : c'est le seul fichier qui connaît à la fois `MqttPublisher`, `CaisseSimulee`, `CapteurFactory` et `TypeCapteur`. Aucune autre partie du code ne les combine.
