set(SOURCE "${PLUGINS}/spectrum-analyzer")
read_version(VERSION "${SOURCE}/CMakeLists.txt" "set\\(PLUGIN_VERSION \"([0-9.]+)\"\\)")

set(CIRCUIT_FORGE_JUCE_DEFINITIONS
    JucePlugin_Name="${NAME}" JucePlugin_Desc="Professional FFT spectrum analyzer with LUFS metering" JucePlugin_Manufacturer="Dusk Audio"
    JucePlugin_VersionString="${VERSION}" JucePlugin_IsSynth=0 JucePlugin_WantsMidiInput=0
    JucePlugin_ProducesMidiOutput=0 JucePlugin_IsMidiEffect=0 JucePlugin_EditorRequiresKeyboardFocus=0
    JUCE_FORCE_USE_LEGACY_PARAM_IDS=1)
include("${CIRCUIT_FORGE}/cmake/circuit-forge-juce.cmake")

add_library(plugin_processor OBJECT "${SOURCE}/Source/PluginProcessor.cpp" "${SOURCE}/core/FFTProcessor.cpp" "${SOURCE}/core/LUFSMeter.cpp")
target_include_directories(plugin_processor PUBLIC "${SOURCE}/Source" "${PLUGINS}/shared" "${PLUGINS}/shared-daf/dsp" "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_compile_options(plugin_processor PRIVATE -w)
target_link_libraries(plugin_processor PUBLIC circuit_forge_juce)

if(CIRCUIT_FORGE_VARIANT STREQUAL "editor")
    target_sources(plugin_processor PRIVATE "${SOURCE}/Source/PluginEditor.cpp" "${SOURCE}/Source/UI/SpectrumDisplay.cpp"
        "${SOURCE}/Source/UI/MeterPanel.cpp" "${PLUGINS}/shared/LEDMeter.cpp")
    target_compile_definitions(plugin_processor PUBLIC DUSK_READINGS_FROM_OUTSIDE=1)
    circuit_forge_binary_data(WEB_FONTS WebFonts "${FONTS}/LiberationSans-Regular.ttf" "${FONTS}/LiberationSans-Bold.ttf")
    add_executable(plugin_editor "${HERE}/editor.cpp" ${WEB_FONTS})
    target_link_libraries(plugin_editor PRIVATE plugin_processor)
    circuit_forge_editor(plugin_editor BUNDLE "${BUNDLE}" PAGE "${HERE}/index.html")
else()
    target_compile_definitions(plugin_processor PUBLIC DUSK_HEADLESS=1)
    set(wrapper "${CIRCUIT_FORGE}/modules/wclap_juce/plugin.cpp")
    add_executable(plugin_module "${HERE}/module.cpp" "${wrapper}")
    target_link_libraries(plugin_module PRIVATE plugin_processor)
    set_source_files_properties("${wrapper}" PROPERTIES COMPILE_DEFINITIONS createPluginFilter=createGuardedPlugin)
    circuit_forge_module(plugin_module BUNDLE "${BUNDLE}")
endif()
