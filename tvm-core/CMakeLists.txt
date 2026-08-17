cmake_minimum_required(VERSION 3.16)
project(tvm_core CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)

# Paho MQTT C++ (installé dans /usr/local par le Dockerfile builder)
find_library(PAHO_MQTT_CPP_LIB paho-mqttpp3 REQUIRED)
find_library(PAHO_MQTT_C_LIB paho-mqtt3as REQUIRED)

# nlohmann/json : header-only, récupéré via FetchContent.
include(FetchContent)
FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
)
FetchContent_MakeAvailable(json)

add_library(tvm_core_lib
    src/MachineEtats.cpp
    src/EtatIdle.cpp
    src/EtatSelectionDestination.cpp
    src/EtatPaiement.cpp
    src/EtatImpression.cpp
    src/EtatTermine.cpp
    src/EtatErreur.cpp
    src/Logger.cpp
    src/MqttClient.cpp
)
target_include_directories(tvm_core_lib PUBLIC include)
target_link_libraries(tvm_core_lib PUBLIC
    ${PAHO_MQTT_CPP_LIB}
    ${PAHO_MQTT_C_LIB}
    Threads::Threads
    nlohmann_json::nlohmann_json
)

add_executable(tvm_core src/main.cpp)
target_link_libraries(tvm_core PRIVATE tvm_core_lib)

# ---- Tests ----
enable_testing()
add_subdirectory(tests)
