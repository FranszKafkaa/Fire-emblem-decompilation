cmake_minimum_required(VERSION 3.20)

project(fe_native_decomp
    VERSION 0.1.0
    DESCRIPTION "Native C++ reimplementation workspace for Fire Emblem GBA"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(SDL2 REQUIRED CONFIG)

add_library(fe_core
    src/app_rom_workflow.cpp
    src/engine_catalog.cpp
    src/engine_combat.cpp
    src/engine_metadata.cpp
    src/engine_numeric_table.cpp
    src/gba_lz77.cpp
    src/gba_rom.cpp
    src/gba_pointer_scan.cpp
)

target_include_directories(fe_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_options(fe_core
    PRIVATE
        $<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

add_executable(fe_native
    src/app_ui.cpp
    src/main.cpp
)

target_link_libraries(fe_native
    PRIVATE
        fe_core
        SDL2::SDL2
)

add_executable(fe_dump
    tools/fe_dump.cpp
)

target_link_libraries(fe_dump
    PRIVATE fe_core
)

add_executable(fe_extract
    tools/fe_extract.cpp
)

target_link_libraries(fe_extract
    PRIVATE fe_core
)

enable_testing()

add_executable(fe_engine_tests
    tests/engine_combat_tests.cpp
)

target_link_libraries(fe_engine_tests
    PRIVATE fe_core
)

add_test(NAME fe_engine_tests COMMAND fe_engine_tests)
set_tests_properties(fe_engine_tests PROPERTIES
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)

add_executable(fe_app_tests
    tests/app_workflow_tests.cpp
)

target_link_libraries(fe_app_tests
    PRIVATE fe_core
)

add_test(NAME fe_app_tests COMMAND fe_app_tests)
set_tests_properties(fe_app_tests PROPERTIES
    WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
)
