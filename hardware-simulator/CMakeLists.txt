cmake_minimum_required(VERSION 3.16)
project(hardware_simulator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_compile_options(-Wall -Wextra -Wpedantic)

find_package(Threads REQUIRED)

# Paho MQTT C++ (installé dans /usr/local par le Dockerfile builder)
find_library(PAHO_MQTT_CPP_LIB paho-mqttpp3 REQUIRED)
find_library(PAHO_MQTT_C_LIB paho-mqtt3as REQUIRED)

add_library(hardware_simulator_lib
    src/CapteurFactory.cpp
    src/CapteurPiece.cpp
    src/CapteurCarte.cpp
    src/CapteurSelection.cpp
    src/CapteurPanne.cpp
    src/MqttPublisher.cpp
    src/CaisseSimulee.cpp
)
target_include_directories(hardware_simulator_lib PUBLIC include)
target_link_libraries(hardware_simulator_lib PUBLIC
    ${PAHO_MQTT_CPP_LIB}
    ${PAHO_MQTT_C_LIB}
    Threads::Threads
)

add_executable(hardware_simulator src/main.cpp)
target_link_libraries(hardware_simulator PRIVATE hardware_simulator_lib)

# ---- Tests ----
enable_testing()
add_subdirectory(tests)
