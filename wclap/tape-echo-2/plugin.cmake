include("${CMAKE_CURRENT_LIST_DIR}/../daf/plugin.cmake")
dusk_daf_plugin(tape-echo MACRO TE2 CORE TapeEchoDSP.cpp EDITOR TapeEchoUI.cpp EDITOR_CORE TapeEchoDSP.cpp) # its conversion of the speed
