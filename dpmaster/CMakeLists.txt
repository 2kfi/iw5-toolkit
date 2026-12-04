cmake_minimum_required(VERSION 3.16)
project(dpmaster LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(dpmaster_core STATIC
    src/address.cpp
    src/config.cpp
    src/protocol.cpp
    src/registry.cpp
    src/master_server.cpp
)
target_include_directories(dpmaster_core PUBLIC include)

add_executable(dpmaster src/main.cpp)
target_link_libraries(dpmaster PRIVATE dpmaster_core)

if(WIN32)
    target_link_libraries(dpmaster_core PUBLIC ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_protocol tests/test_protocol.cpp)
    target_link_libraries(test_protocol PRIVATE dpmaster_core)
    add_test(NAME protocol COMMAND test_protocol)

    add_executable(test_registry tests/test_registry.cpp)
    target_link_libraries(test_registry PRIVATE dpmaster_core)
    add_test(NAME registry COMMAND test_registry)

    add_executable(test_integration tests/test_integration.cpp)
    target_link_libraries(test_integration PRIVATE dpmaster_core)
    add_test(NAME integration COMMAND test_integration)
endif()
