cmake_minimum_required(VERSION 3.16)
project(dwstub LANGUAGES CXX VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(dwstub_core STATIC
    src/config.cpp
    src/inspect.cpp
    src/server.cpp
)
target_include_directories(dwstub_core PUBLIC include)

add_executable(dwstub src/main.cpp)
target_link_libraries(dwstub PRIVATE dwstub_core)

if(WIN32)
    target_link_libraries(dwstub_core PUBLIC ws2_32)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(test_inspect tests/test_inspect.cpp)
    target_link_libraries(test_inspect PRIVATE dwstub_core)
    add_test(NAME inspect COMMAND test_inspect)

    add_executable(test_config tests/test_config.cpp)
    target_link_libraries(test_config PRIVATE dwstub_core)
    add_test(NAME config COMMAND test_config)

    add_executable(test_server tests/test_server.cpp)
    target_link_libraries(test_server PRIVATE dwstub_core)
    add_test(NAME server COMMAND test_server)
endif()
