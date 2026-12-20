cmake_minimum_required(VERSION 3.20)
project(AstraBridge VERSION 0.2.0 DESCRIPTION "Experimental Android compatibility and translation engine for Windows" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(libzip CONFIG REQUIRED)

add_library(abridge_core
    src/apk_inspector.cpp
    src/manifest_parser.cpp
    src/dex_analyzer.cpp
)
target_include_directories(abridge_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(abridge_core PRIVATE libzip::zip)

if(MSVC)
    target_compile_options(abridge_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(abridge_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(astrabridge src/main.cpp)
target_link_libraries(astrabridge PRIVATE abridge_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(abridge_tests tests/unit_tests.cpp)
    target_link_libraries(abridge_tests PRIVATE abridge_core libzip::zip)
    add_test(NAME abridge_unit_tests COMMAND abridge_tests)
endif()
