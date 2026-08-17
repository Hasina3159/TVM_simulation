include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
# Empêche l'installation de gtest dans le système lors du build.
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(hardware_simulator_tests
    test_capteurs.cpp
)

target_link_libraries(hardware_simulator_tests
    PRIVATE
        hardware_simulator_lib
        gtest_main
)

include(GoogleTest)
gtest_discover_tests(hardware_simulator_tests)
