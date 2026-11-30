# template_vault: Vaults of blocks: arches, barrels, domes, ribbed, surface and Calgary vaults, a template of wood (https://github.com/petrasvestartas/wood).
#
# Built two ways:
#   - inside wood, as the submodule wood/templates/vault: wood is configured already and builds this
#     template's examples and tests with its own (WOOD_TEMPLATE_TARGETS);
#   - on its own, `cmake -S . -B build`: wood from WOOD_LOCAL, else ../wood beside this repository, else a
#     clone of wood main (without its template submodules); only wood_core is built from it.
cmake_minimum_required(VERSION 3.27)
project(template_vault CXX)

# ═══════════════════════════════════════════════════════════════════════════
# wood
# ═══════════════════════════════════════════════════════════════════════════
if(NOT TARGET wood_core)
    set(CMAKE_CXX_STANDARD 23)
    set(CMAKE_CXX_STANDARD_REQUIRED True)
    set(CMAKE_BUILD_TYPE Release)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    if(MSVC)
        add_compile_options(/utf-8)
    endif()
    set(WOOD_LOCAL "$ENV{WOOD_LOCAL}" CACHE PATH "Local wood checkout; ../wood beside this repository, or a clone of wood main when empty")
    if(NOT WOOD_LOCAL AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../wood/CMakeLists.txt")
        set(WOOD_LOCAL "${CMAKE_CURRENT_SOURCE_DIR}/../wood")
    endif()
    include(FetchContent)
    if(WOOD_LOCAL)
        message(STATUS "template_vault: using local wood at ${WOOD_LOCAL}")
        add_subdirectory(${WOOD_LOCAL} ${CMAKE_BINARY_DIR}/wood)
    else()
        FetchContent_Declare(wood
            GIT_REPOSITORY https://github.com/petrasvestartas/wood.git
            GIT_TAG        main
            GIT_SHALLOW    TRUE
            GIT_SUBMODULES ""
        )
        FetchContent_MakeAvailable(wood)
    endif()
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()

# ═══════════════════════════════════════════════════════════════════════════
# The template
# ═══════════════════════════════════════════════════════════════════════════
# Headers are included from this repository's root, as `src/templates/vault/...`, the same path as inside wood.
add_library(template_vault STATIC
    src/templates/vault/arch.cpp
    src/templates/vault/barrel.cpp
    src/templates/vault/calgary_vault.cpp
    src/templates/vault/cloister_vault.cpp
    src/templates/vault/cross_vault.cpp
    src/templates/vault/dome.cpp
    src/templates/vault/gothic_ribbed_vault.cpp
    src/templates/vault/planarity.cpp
    src/templates/vault/surface_division.cpp
    src/templates/vault/surface_vault.cpp
    src/templates/vault/vault.cpp
    src/templates/vault/vault_surfaces.cpp
    src/templates/vault/wall.cpp
)
target_include_directories(template_vault PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(template_vault PUBLIC $<COMPILE_ONLY:wood_core>)
if(NOT MSVC)
    target_compile_options(template_vault PRIVATE -Wall -Wextra -Wpedantic)
endif()
target_precompile_headers(template_vault REUSE_FROM wood_core)

# examples, tests and tools: when this repository is the project, or wood builds its templates' targets
if(NOT PROJECT_IS_TOP_LEVEL AND NOT WOOD_TEMPLATE_TARGETS)
    return()
endif()
if(PROJECT_IS_TOP_LEVEL)
    enable_testing()
endif()

# ═══════════════════════════════════════════════════════════════════════════
# Examples
# ═══════════════════════════════════════════════════════════════════════════
set(TEMPLATE_VAULT_EXAMPLES
    templates_vault_10_surface_subdivisions
    templates_vault_11_shifted_facets
    templates_vault_13_calgary_dual_shell
    templates_vault_14_vault_surfaces
    templates_vault_1_arch
    templates_vault_2_barrel
    templates_vault_4_dome
    templates_vault_5_wall
    templates_vault_6_cross_vault
    templates_vault_7_cloister_vault
    templates_vault_9_gothic_ribbed_vault
)
foreach(example IN LISTS TEMPLATE_VAULT_EXAMPLES)
    ADD_EXE(${example} examples/${example}.cpp)
    target_link_libraries(${example} PRIVATE template_vault)
endforeach()

# ═══════════════════════════════════════════════════════════════════════════
# Tests
# ═══════════════════════════════════════════════════════════════════════════
# Each throws with what it measured when a check fails; ctest runs them, from this repository's root.
foreach(test IN ITEMS vault_assembly vault_surfaces)
    ADD_EXE(${test} tests/${test}.cpp)
    target_link_libraries(${test} PRIVATE template_vault)
    add_test(NAME ${test} COMMAND $<TARGET_FILE:${test}> WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(${test} PROPERTIES LABELS template)
endforeach()
