cmake_minimum_required(VERSION 3.16)
project(iw5c LANGUAGES CXX VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(iw5c_core STATIC
    src/config.cpp
    src/render.cpp
    src/protocol.cpp
)
target_include_directories(iw5c_core PUBLIC include)

add_executable(iw5c src/main.cpp)
target_link_libraries(iw5c PRIVATE iw5c_core)

if(WIN32)
    target_link_libraries(iw5c_core PUBLIC ws2_32)
endif()

find_package(Python3 COMPONENTS Interpreter QUIET)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_config tests/test_config.cpp)
    target_link_libraries(test_config PRIVATE iw5c_core)
    add_test(NAME config COMMAND test_config)

    add_executable(test_render tests/test_render.cpp)
    target_link_libraries(test_render PRIVATE iw5c_core)
    add_test(NAME render COMMAND test_render)

    add_executable(test_protocol tests/test_protocol.cpp)
    target_link_libraries(test_protocol PRIVATE iw5c_core)
    add_test(NAME protocol COMMAND test_protocol)

    if(Python3_Interpreter_FOUND)
        add_test(NAME docs COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_docs.py)
        add_test(NAME docs_selftest COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tools/check_docs.py --self-test)
    endif()
endif()
