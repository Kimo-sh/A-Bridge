cmake_minimum_required(VERSION 3.20)
project(Wizky VERSION 0.3.0 DESCRIPTION "Experimental Android compatibility project for Windows x64" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(libzip CONFIG REQUIRED)

add_library(abridge_core
    src/apk_inspector.cpp
    src/manifest_parser.cpp
    src/dex_analyzer.cpp
    src/guest_runtime.cpp
    src/adb_guest_runtime.cpp
    src/android_emulator_discovery.cpp
    src/android_emulator_launcher.cpp
)
target_include_directories(abridge_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(abridge_core PRIVATE libzip::zip)

if(MSVC)
    target_compile_options(abridge_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(abridge_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(wizky src/main.cpp)
target_link_libraries(wizky PRIVATE abridge_core)

include(CTest)
if(BUILD_TESTING)
    add_executable(abridge_tests tests/unit_tests.cpp)
    target_link_libraries(abridge_tests PRIVATE abridge_core libzip::zip)
    add_test(NAME abridge_unit_tests COMMAND abridge_tests)

    if(WIN32)
        add_test(NAME wizky_host_info_text COMMAND wizky --host-info)
        set_tests_properties(wizky_host_info_text PROPERTIES
            PASS_REGULAR_EXPRESSION "Android runtime backend: ADB emulator bridge (experimental)")

        add_test(NAME wizky_host_info_json COMMAND wizky --host-info --json)
        set_tests_properties(wizky_host_info_json PROPERTIES
            PASS_REGULAR_EXPRESSION "\"runtime_backend_integrated\": true")
    endif()

    add_test(NAME wizky_runtime_info_text COMMAND wizky --runtime-info)
    set_tests_properties(wizky_runtime_info_text PROPERTIES
        PASS_REGULAR_EXPRESSION "Guest backend: android-emulator-adb")

    add_test(NAME wizky_runtime_info_json COMMAND wizky --runtime-info --json)
    set_tests_properties(wizky_runtime_info_json PROPERTIES
        PASS_REGULAR_EXPRESSION "\"backend\": \"android-emulator-adb\"")
endif()

if(WIN32)
    add_executable(wizky_manager WIN32 src/app_manager_win32.cpp)
    target_link_libraries(wizky_manager PRIVATE abridge_core comctl32 comdlg32)
    if(MSVC)
        target_compile_options(wizky_manager PRIVATE /W4 /permissive-)
    endif()
endif()
