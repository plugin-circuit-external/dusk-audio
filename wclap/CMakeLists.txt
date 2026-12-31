# Dusk Audio's plugins as WCLAPs, see circuit-forge/cmake/circuit-forge.cmake for the two configurations. One configuration builds one of
# them (CIRCUIT_FORGE_BUNDLE). Titles and descriptions are in port.toml.
cmake_minimum_required(VERSION 3.25)
project(dusk-audio-wclap LANGUAGES C CXX ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CIRCUIT_FORGE "${CMAKE_CURRENT_LIST_DIR}/../../circuit-forge" CACHE PATH "circuit-forge checkout")
set(CIRCUIT_FORGE_BUNDLE "4k-eq-2" CACHE STRING "the name of a folder here")

if(NOT EXISTS "${CMAKE_CURRENT_LIST_DIR}/${CIRCUIT_FORGE_BUNDLE}/plugin.cmake")
    message(FATAL_ERROR "wclap/ has no ${CIRCUIT_FORGE_BUNDLE}")
endif()

set(PLUGINS "${CMAKE_CURRENT_LIST_DIR}/../plugins")
set(BUNDLE "${CMAKE_BINARY_DIR}/${CIRCUIT_FORGE_BUNDLE}.wclap")
set(FONTS "${CMAKE_CURRENT_LIST_DIR}/fonts")
set(HERE "${CMAKE_CURRENT_LIST_DIR}/${CIRCUIT_FORGE_BUNDLE}")

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS port.toml)
file(READ port.toml TEXTS)
if(NOT TEXTS MATCHES "\\[bundle\\.${CIRCUIT_FORGE_BUNDLE}\\]\ntitle = \"([^\"]+)\"\ndescription = \"([^\"]+)\"")
    message(FATAL_ERROR "wclap/port.toml has no title and description of ${CIRCUIT_FORGE_BUNDLE}")
endif()
set(NAME "${CMAKE_MATCH_1}")
set(DESCRIPTION "${CMAKE_MATCH_2}")

# <out> gets the version that the original's own build file has
function(read_version out file pattern)
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
    file(READ "${file}" text)
    if(NOT text MATCHES "${pattern}")
        message(FATAL_ERROR "${file} has no version")
    endif()
    set(${out} "${CMAKE_MATCH_1}" PARENT_SCOPE)
endfunction()

# Defines the target plugin, and PAGE (JUCE) or INFO (DAF: the folder of DafPluginInfo.h)
include("${HERE}/plugin.cmake")

# The kit's build script looks for these calls in this file
if(EMSCRIPTEN AND INFO)
    circuit_forge_dpf_editor(plugin BUNDLE "${BUNDLE}" INFO "${INFO}")
elseif(EMSCRIPTEN)
    circuit_forge_editor(plugin BUNDLE "${BUNDLE}" PAGE "${PAGE}")
elseif(INFO)
    circuit_forge_dpf_module(plugin BUNDLE "${BUNDLE}" INFO "${INFO}")
else()
    circuit_forge_module(plugin BUNDLE "${BUNDLE}")
endif()
