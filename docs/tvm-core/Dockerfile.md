# `Dockerfile` — Image du module `tvm-core`

**Fichier :** `tvm-core/Dockerfile`

## Structure identique à `hardware-simulator/Dockerfile`

Même stratégie multi-stage (`builder` → `runtime`), même compilation de Paho MQTT C et C++ depuis les sources — voir `../hardware-simulator/Dockerfile.md` pour le détail complet de cette logique commune.

## Seule différence fonctionnelle

```dockerfile
ENV MQTT_BROKER_HOST=mqtt-broker
ENV MQTT_BROKER_PORT=1883
```
Pas de variable `EVENT_INTERVAL_MS` (spécifique à `hardware-simulator`, sans équivalent côté `tvm-core` qui réagit aux événements plutôt que de les générer périodiquement — sa seule notion de "temps" est le timeout d'inactivité, configuré dans le code via `ConfigManager`, pas via une variable d'environnement).

## Point commun implicite avec `nlohmann/json`

Bien que `nlohmann::json` soit récupérée via `FetchContent` par CMake (pas par le `Dockerfile` directement), c'est bien pendant l'étape `RUN cmake -S . -B build ... && cmake --build build ...` du stage `builder` que cette bibliothèque est téléchargée et ses headers rendus disponibles à la compilation — le `Dockerfile` n'a donc besoin d'aucune étape supplémentaire par rapport à celui de `hardware-simulator` pour cette dépendance.

## Relations avec le reste du projet
Structure jumelle de `hardware-simulator/Dockerfile`. Les deux modules partagent la même image de base (`ubuntu:22.04`) pour les stages `builder` et `runtime`, ce qui permet à Docker de réutiliser certaines couches communes lors du build (téléchargement de l'image de base, installation des paquets `apt` identiques).
