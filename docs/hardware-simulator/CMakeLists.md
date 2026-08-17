# `CMakeLists.txt` — Build système du module `hardware-simulator`

**Fichiers :** `hardware-simulator/CMakeLists.txt`, `hardware-simulator/tests/CMakeLists.txt`

## Configuration du projet
```cmake
cmake_minimum_required(VERSION 3.16)
project(hardware_simulator CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)
```
- C++17 imposé (`CXX_STANDARD_REQUIRED ON` : échoue si le compilateur ne le supporte pas, plutôt que de silencieusement se replier sur une version antérieure).
- `CXX_EXTENSIONS OFF` : désactive les extensions propriétaires du compilateur (ex. GNU), pour un code strictement portable.
- `-Wall -Wextra -Wpedantic` : active un ensemble large d'avertissements — exigence explicite du cahier des charges ("compilation sans warning").

## Dépendances externes

```cmake
find_package(Threads REQUIRED)
find_library(PAHO_MQTT_CPP_LIB paho-mqttpp3 REQUIRED)
find_library(PAHO_MQTT_C_LIB paho-mqtt3as REQUIRED)
```
- `Threads::Threads` : lie `pthread` (nécessaire pour `std::thread`, `std::mutex` sur Linux).
- Paho MQTT C++ (`paho-mqttpp3`) et sa dépendance Paho MQTT C (`paho-mqtt3as`) : recherchées comme bibliothèques déjà installées sur le système — c'est le `Dockerfile` (stage `builder`) qui les compile depuis les sources et les installe dans `/usr/local` avant que CMake ne soit invoqué (voir `Dockerfile.md`).

## Bibliothèque et exécutable

```cmake
add_library(hardware_simulator_lib
    src/CapteurFactory.cpp src/CapteurPiece.cpp src/CapteurCarte.cpp
    src/CapteurSelection.cpp src/CapteurPanne.cpp src/MqttPublisher.cpp src/CaisseSimulee.cpp
)
target_include_directories(hardware_simulator_lib PUBLIC include)
target_link_libraries(hardware_simulator_lib PUBLIC ${PAHO_MQTT_CPP_LIB} ${PAHO_MQTT_C_LIB} Threads::Threads)

add_executable(hardware_simulator src/main.cpp)
target_link_libraries(hardware_simulator PRIVATE hardware_simulator_lib)
```
Toute la logique métier est compilée dans une **bibliothèque statique intermédiaire** (`hardware_simulator_lib`), séparée de `main.cpp`. Ce découpage permet à `tests/CMakeLists.txt` de lier cette même bibliothèque dans l'exécutable de tests, sans dépendre du `main()` de production (qui contiendrait une boucle infinie incompatible avec un exécutable de test).

## Sous-répertoire des tests

```cmake
enable_testing()
add_subdirectory(tests)
```
`enable_testing()` active le support CTest pour ce répertoire et ses sous-répertoires ; `add_subdirectory(tests)` inclut le second `CMakeLists.txt`.

### `tests/CMakeLists.txt`
```cmake
include(FetchContent)
FetchContent_Declare(googletest GIT_REPOSITORY ... GIT_TAG v1.14.0)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(hardware_simulator_tests test_capteurs.cpp)
target_link_libraries(hardware_simulator_tests PRIVATE hardware_simulator_lib gtest_main)

include(GoogleTest)
gtest_discover_tests(hardware_simulator_tests)
```
- `FetchContent` télécharge et compile GoogleTest à la volée pendant le build (pas de dépendance système à installer manuellement).
- `INSTALL_GTEST OFF` : évite que la cible `install` du projet principal n'installe aussi GoogleTest sur le système.
- `gtest_discover_tests` : découvre automatiquement chaque `TEST()`/`TEST_F()` du fichier et l'enregistre comme un test CTest individuel (plutôt qu'un seul gros test opaque) — permet `ctest --output-on-failure` avec un rapport détaillé par cas.

## Relations avec le reste du projet
Invoqué par le `Dockerfile` (stage `builder`) via `cmake -S . -B build && cmake --build build`. Le binaire résultant (`build/hardware_simulator`) est ensuite copié dans l'image runtime finale.
