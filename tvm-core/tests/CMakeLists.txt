include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(tvm_core_tests
    test_machine_etats.cpp
)

target_link_libraries(tvm_core_tests
    PRIVATE
        tvm_core_lib
        gtest_main
)

include(GoogleTest)
gtest_discover_tests(tvm_core_tests)
