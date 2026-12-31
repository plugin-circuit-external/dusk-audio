include("${CMAKE_CURRENT_LIST_DIR}/../daf/plugin.cmake")
dusk_daf_plugin(TapeMachine MACRO TM2 SYSTEM_FONT CORE TapeMachineDSP.cpp TapeMachineSwitcher.cpp EDITOR TapeMachineUI.cpp)
