#pragma once

/** What TapeMachine 2's editor shows of the engine: VU and peaks, each left and right, linear. */
struct Readings
{
    float inVu[2], outVu[2], inPeak[2], outPeak[2];
};

constexpr const char *kPresetFolder = "TapeMachine2", *kPresetExtension = ".tmpreset";
