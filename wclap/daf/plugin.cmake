# What the DAF plugins have in common, apart from 4K EQ 2, which has a build file of its own.
#
#   dusk_daf_plugin(<folder in plugins/> MACRO TM2
#       CORE <engine's files for the module>...
#       EDITOR <the original's editor>...
#       [EDITOR_CORE <engine's files that the editor needs, too>...]
#       [SYSTEM_FONT])     the editor looks for a bold font of the system's
macro(dusk_daf_plugin folder)
    cmake_parse_arguments(DUSK "SYSTEM_FONT" "MACRO" "CORE;EDITOR;EDITOR_CORE" ${ARGN})
    set(SOURCE "${PLUGINS}/${folder}/daf-plugin")
    set(SHARED "${PLUGINS}/shared-daf")
    set(DAF_FILES "${CMAKE_CURRENT_LIST_DIR}/../daf")
    set(CIRCUIT_FORGE_DPF "${CMAKE_CURRENT_LIST_DIR}/../../external/DAF")
    read_version(VERSION "${SOURCE}/CMakeLists.txt" "project\\([A-Za-z0-9]+ VERSION ([0-9.]+)\\)")
    string(REPLACE "." ";" parts "${VERSION}")
    list(GET parts 0 VERSION_MAJOR)
    list(GET parts 1 VERSION_MINOR)
    list(GET parts 2 VERSION_PATCH)

    include("${DAF_FILES}/circuit-forge-daf.cmake")

    if(EMSCRIPTEN)
        list(TRANSFORM DUSK_EDITOR PREPEND "${SOURCE}/")
        list(TRANSFORM DUSK_EDITOR_CORE PREPEND "${PLUGINS}/${folder}/core/")
        add_executable(plugin "${HERE}/editor.cpp" ${DUSK_EDITOR} ${DUSK_EDITOR_CORE} "${DAF_FILES}/DearImGui.cpp")
        if(DUSK_SYSTEM_FONT)
            set(font "${FONTS}/LiberationSans-Bold.ttf") # the first one that DuskImGuiFont.hpp looks for
            target_link_options(plugin PRIVATE "SHELL:--embed-file \"${font}@/usr/share/fonts/truetype/LiberationSans-Bold.ttf\"")
            set_property(TARGET plugin APPEND PROPERTY LINK_DEPENDS "${font}")
        endif()
    else()
        list(TRANSFORM DUSK_CORE PREPEND "${PLUGINS}/${folder}/core/")
        file(GLOB shell "${SOURCE}/*Plugin.cpp")
        add_executable(plugin "${HERE}/module.cpp" ${shell} ${DUSK_CORE})
        target_compile_definitions(plugin PRIVATE WCLAP_DPF_VERSION="${VERSION}" WCLAP_DPF_DESCRIPTION="${DESCRIPTION}")
    endif()
    target_include_directories(plugin PRIVATE "${SOURCE}" "${PLUGINS}/${folder}/core" "${SHARED}" "${SHARED}/dsp" "${SHARED}/ui"
        "${CIRCUIT_FORGE_DPF}/widgets/imgui" "${CIRCUIT_FORGE_DPF}/widgets/dusk")
    target_compile_definitions(plugin PRIVATE WCLAP_DPF_ACCESS=1 ${DUSK_MACRO}_VERSION_MAJOR=${VERSION_MAJOR}
        ${DUSK_MACRO}_VERSION_MINOR=${VERSION_MINOR} ${DUSK_MACRO}_VERSION_PATCH=${VERSION_PATCH})
    set(INFO "${SOURCE}")
endmacro()

# dusk_daf_font(<symbol> <file name in shared-daf/fonts/BarlowCondensed> <name>.inc): a font as a C array, for editors that include one
# from the build folder
function(dusk_daf_font symbol ttf out)
    set(font "${PLUGINS}/shared-daf/fonts/BarlowCondensed/${ttf}")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${font}")
    file(READ "${font}" bytes HEX)
    file(SIZE "${font}" size)
    string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/generated/${out}" @ONLY
        CONTENT "static const unsigned char ${symbol}[] = {${bytes}};\nstatic const unsigned int ${symbol}_len = ${size}u;\n")
endfunction()
