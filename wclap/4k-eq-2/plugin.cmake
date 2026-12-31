set(SOURCE "${PLUGINS}/4k-eq/daf-plugin")
set(SHARED "${PLUGINS}/shared-daf")
set(CIRCUIT_FORGE_DPF "${CMAKE_CURRENT_LIST_DIR}/../../external/DAF")
read_version(VERSION "${SOURCE}/CMakeLists.txt" "project\\(FourKEQ2DAF VERSION ([0-9.]+)\\)")
string(REPLACE "." ";" parts "${VERSION}")
list(GET parts 0 VERSION_MAJOR)
list(GET parts 1 VERSION_MINOR)
list(GET parts 2 VERSION_PATCH)

include("${CMAKE_CURRENT_LIST_DIR}/../daf/circuit-forge-daf.cmake")

if(EMSCRIPTEN)
    # The original takes a bold face of the system's: this is the first one it looks for
    set(font "${FONTS}/LiberationSans-Bold.ttf")
    add_executable(plugin "${HERE}/editor.cpp" "${SOURCE}/FourKEQUI.cpp" "${CIRCUIT_FORGE_DPF}/widgets/imgui/DearImGui.cpp")
    target_link_options(plugin PRIVATE "SHELL:--embed-file \"${font}@/usr/share/fonts/truetype/LiberationSans-Bold.ttf\"")
    set_property(TARGET plugin APPEND PROPERTY LINK_DEPENDS "${font}")
else()
    add_executable(plugin "${HERE}/module.cpp" "${SOURCE}/FourKEQPlugin.cpp")
    target_compile_definitions(plugin PRIVATE WCLAP_DPF_VERSION="${VERSION}" WCLAP_DPF_DESCRIPTION="${DESCRIPTION}")
endif()
target_sources(plugin PRIVATE "${SHARED}/dsp/FourKEQDSP.cpp") # the editor draws the curve with it
target_include_directories(plugin PRIVATE "${SHARED}" "${SHARED}/dsp" "${SHARED}/ui"
    "${CIRCUIT_FORGE_DPF}/widgets/imgui" "${CIRCUIT_FORGE_DPF}/widgets/dusk")
target_compile_definitions(plugin PRIVATE WCLAP_DPF_ACCESS=1
    FOURKEQ2_VERSION_MAJOR=${VERSION_MAJOR} FOURKEQ2_VERSION_MINOR=${VERSION_MINOR} FOURKEQ2_VERSION_PATCH=${VERSION_PATCH})

if(EMSCRIPTEN)
    circuit_forge_dpf_editor(plugin BUNDLE "${BUNDLE}" INFO "${SOURCE}")
else()
    circuit_forge_dpf_module(plugin BUNDLE "${BUNDLE}" INFO "${SOURCE}")
endif()
