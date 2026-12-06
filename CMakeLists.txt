cmake_minimum_required(VERSION 3.20)

project(lutherie VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CPACK_PACKAGE_NAME "lutherie")
set(CPACK_PACKAGE_VERSION "0.1")
set(CPACK_GENERATOR "TGZ")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Lutherie is a modular synthesis application")

include(CPack)
include(GNUInstallDirs)

option(LUTHERIE_DEVELOPMENT_BUILD "Use build-tree resources" ON)
option(LUTHERIE_DEPLOY_QT "Bundle Qt runtime libraries" OFF)

# Python code generation
find_package(Python3 REQUIRED COMPONENTS Interpreter)

# Component header generation

set(COMPONENT_GENERATOR
    ${CMAKE_SOURCE_DIR}/tools/codegen/generate_component_headers.py
)

# synth: Components.hpp
set(SYNTH_COMPONENT_DIR
    ${CMAKE_SOURCE_DIR}/synth/components
)
add_custom_command(
    OUTPUT ${SYNTH_COMPONENT_DIR}/Components.hpp
    COMMAND
        ${Python3_EXECUTABLE}
        ${COMPONENT_GENERATOR}
        --components ${SYNTH_COMPONENT_DIR}
        --template ${SYNTH_COMPONENT_DIR}/Components.hpp.in
        --target components
    DEPENDS
        ${COMPONENT_GENERATOR}
        ${SYNTH_COMPONENT_DIR}/Components.hpp.in
    COMMENT "Generating Components.hpp"
    VERBATIM
)

add_custom_target(generate_components
    DEPENDS ${SYNTH_COMPONENT_DIR}/Components.hpp
)

# shared: ComponentType.hpp
set(SHARED_COMPONENT_DIR
    ${CMAKE_SOURCE_DIR}/shared/components
)

add_custom_command(
    OUTPUT ${SHARED_COMPONENT_DIR}/ComponentType.hpp
    COMMAND
        ${Python3_EXECUTABLE}
        ${COMPONENT_GENERATOR}
        --components ${SHARED_COMPONENT_DIR}
        --template ${SHARED_COMPONENT_DIR}/ComponentType.hpp.in
        --target component_type
    DEPENDS
        ${COMPONENT_GENERATOR}
        ${SHARED_COMPONENT_DIR}/ComponentType.hpp.in
    COMMENT "Generating ComponentType.hpp"
    VERBATIM
)

add_custom_target(generate_component_type
    DEPENDS ${SHARED_COMPONENT_DIR}/ComponentType.hpp
)

# Project libraries and applications
add_subdirectory(shared)
add_subdirectory(synth)
add_subdirectory(gui)
add_subdirectory(launcher)