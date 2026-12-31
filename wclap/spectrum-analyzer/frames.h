#pragma once

#include <cstdint>

/** What the page and the module of Spectrum Analyzer exchange beside parameters and state. The page has the original's processor too, but
    no audio reaches it: its FFT gets the module's samples, its meters the module's readings. */
namespace spectrum_frames
{
enum Type : uint8_t
{
    kSize = 64,  // both ways: Size, the editor's, which the original keeps in its settings file
    kSampleRate, // module to page: double
    kReadings,   // module to page: SpectrumAnalyzerProcessor::Readings
    kSamples     // module to page: floats, the channels that the user chose, as mono
};

struct Size
{
    int32_t width, height;
    bool operator== (const Size&) const = default;
};
}
