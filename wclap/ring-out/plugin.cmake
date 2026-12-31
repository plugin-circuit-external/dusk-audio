include("${CMAKE_CURRENT_LIST_DIR}/../daf/plugin.cmake")
# The editor draws the curve with the engine's functions
dusk_daf_plugin(ring-out MACRO RO CORE RingOutDSP.cpp EDITOR RingOutUI.cpp EDITOR_CORE RingOutDSP.cpp)
if(EMSCRIPTEN)
    dusk_daf_font(kRoFontSemiBold BarlowCondensed-SemiBold.ttf RingOutFontSemiBold.inc)
    dusk_daf_font(kRoFontRegular BarlowCondensed-Regular.ttf RingOutFontRegular.inc)
    target_include_directories(plugin PRIVATE "${CMAKE_BINARY_DIR}/generated")
endif()
