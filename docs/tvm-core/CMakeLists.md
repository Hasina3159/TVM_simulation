# `CMakeLists.txt` — Build système du module `tvm-core`

**Fichiers :** `tvm-core/CMakeLists.txt`, `tvm-core/tests/CMakeLists.txt`

## Différences avec `hardware-simulator/CMakeLists.txt`

La structure est quasi identique (voir `../hardware-simulator/CMakeLists.md` pour les explications communes : standard C++17, warnings stricts, Paho MQTT C++, bibliothèque intermédiaire + exécutable + sous-répertoire de tests). La différence notable :

```cmake
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
)
FetchContent_MakeAvailable(json)
...
target_link_libraries(tvm_core_lib PUBLIC
    ${PAHO_MQTT_CPP_LIB} ${PAHO_MQTT_C_LIB} Threads::Threads nlohmann_json::nlohmann_json
)
```
`tvm-core` a besoin de **parser** du JSON (messages hardware entrants) en plus d'en **produire** (messages d'état sortants) — contrairement à `hardware-simulator`, qui ne fait que construire des chaînes JSON à la main sans jamais les relire. La bibliothèque `nlohmann::json`, header-only, est récupérée via `FetchContent` (comme GoogleTest) plutôt que recherchée comme dépendance système — elle ne nécessite aucune étape de compilation séparée dans le `Dockerfile` (contrairement à Paho), juste un téléchargement des headers pendant la configuration CMake.

## Bibliothèque `tvm_core_lib`

```cmake
add_library(tvm_core_lib
    src/MachineEtats.cpp src/EtatIdle.cpp src/EtatSelectionDestination.cpp
    src/EtatPaiement.cpp src/EtatImpression.cpp src/EtatTermine.cpp src/EtatErreur.cpp
    src/Logger.cpp src/MqttClient.cpp
)
```
Regroupe la state machine, les 6 états concrets et les deux observateurs — tout sauf `main.cpp`, réutilisable par l'exécutable de tests (voir `tests/CMakeLists.txt`, identique en structure à celui de `hardware-simulator`).

## Relations avec le reste du projet
Invoqué par `tvm-core/Dockerfile` (stage `builder`). Voir `Dockerfile.md` pour la suite du pipeline de build.
