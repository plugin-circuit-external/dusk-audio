#pragma once

#include <cstdint>

/** What the page and the module of 4K EQ 2 exchange beside the parameters. */
namespace fourk_frames
{
enum Type : uint8_t
{
    kFile = 64,   // both ways: a preset of the user's, see ../daf/user_files.h
    kSampleRate,  // module to page: double, for the curve and the analyzer
    kPeaks,       // module to page: 4 floats, input L and R, output L and R
    kSpectrum     // module to page: the newest kSpectrumSize samples of the analyzer the editor shows, as floats
};

constexpr int kSpectrumSize = 2048; // FourKEQUI's kFftSize

constexpr const char* kPresetFolder = "/DuskAudio/FourKEQ2/presets", *kPresetExtension = ".4kpreset";
}
