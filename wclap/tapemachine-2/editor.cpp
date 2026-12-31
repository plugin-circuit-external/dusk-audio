// The page's half of TapeMachine 2 beside the original's TapeMachineUI.cpp: the functions through which that reads the engine in the
// same process, here with what the module sends.

#include "editor.h"

#include "../daf/readings.h"
#include "TapeMachineAccess.hpp"
#include "readings.h"

namespace
{
dusk_wclap::ReadingsLink<Readings>& link()
{
    static dusk_wclap::ReadingsLink<Readings> instance { kPresetFolder, kPresetExtension };
    return instance;
}

void receiveOwn (uint8_t, const uint8_t*, size_t) {}
} // namespace

#include "../daf/readings_editor.h"

float tapeMachineGetVuL (void*) noexcept { return link().readings.outVu[0]; }
float tapeMachineGetVuR (void*) noexcept { return link().readings.outVu[1]; }
float tapeMachineGetInVuL (void*) noexcept { return link().readings.inVu[0]; }
float tapeMachineGetInVuR (void*) noexcept { return link().readings.inVu[1]; }
float tapeMachineGetInPeakL (void*) noexcept { return link().readings.inPeak[0]; }
float tapeMachineGetInPeakR (void*) noexcept { return link().readings.inPeak[1]; }
float tapeMachineGetOutPeakL (void*) noexcept { return link().readings.outPeak[0]; }
float tapeMachineGetOutPeakR (void*) noexcept { return link().readings.outPeak[1]; }
