// The page's half of 4K EQ 2 beside the original's FourKEQUI.cpp: the functions through which that reads the engine in the same
// process, here with what the module sends.

#include "editor.h"

#include "../daf/user_files.h"
#include "DuskUserPresetStore.hpp"
#include "FourKEQAccess.hpp"
#include "FourKEQDSP.hpp"
#include "frames.h"

#include <cstdlib>
#include <cstring>

using namespace fourk_frames;

namespace
{
float peaks[4] {};
duskaudio::SpectrumRing spectrum;
int8_t askedForPre = 0; // the module starts with the other one

dusk_wclap::UserFiles& files()
{
    // As DuskUserPresetStore.hpp does it
    static dusk_wclap::UserFiles instance { std::string (std::getenv ("HOME")) + "/.config" + kPresetFolder, kPresetExtension };
    return instance;
}

void receiveFrame (uint8_t type, const uint8_t* payload, size_t size)
{
    if (type == kFile)
    {
        files().receive (payload, size);
    }
    else if (type == kSampleRate && size == sizeof (double))
    {
        double rate = 0.0;
        std::memcpy (&rate, payload, sizeof (rate));
        wclap_dpf::setSampleRate (rate);
    }
    else if (type == kPeaks && size == sizeof (peaks))
    {
        std::memcpy (peaks, payload, sizeof (peaks));
    }
    else if (type == kSpectrum && size == kSpectrumSize * sizeof (float))
    {
        for (int i = 0; i < kSpectrumSize; ++i)
        {
            float sample = 0.0f;
            std::memcpy (&sample, payload + (size_t) i * sizeof (sample), sizeof (sample));
            spectrum.push (sample);
        }
    }
}

const duskaudio::SpectrumRing* spectrumOf (bool pre)
{
    if (askedForPre != (int8_t) pre)
    {
        askedForPre = (int8_t) pre;
        const auto wanted = (uint8_t) pre;
        wclap_dpf::sendToPlugin (kSpectrum, &wanted, sizeof (wanted));
    }
    return &spectrum;
}
} // namespace

float fourKEQGetInputPeakL (void*) noexcept { return peaks[0]; }
float fourKEQGetInputPeakR (void*) noexcept { return peaks[1]; }
float fourKEQGetOutputPeakL (void*) noexcept { return peaks[2]; }
float fourKEQGetOutputPeakR (void*) noexcept { return peaks[3]; }
const duskaudio::SpectrumRing* fourKEQGetPreSpectrum (void*) noexcept { return spectrumOf (true); }
const duskaudio::SpectrumRing* fourKEQGetPostSpectrum (void*) noexcept { return spectrumOf (false); }

/** Called by DuskUserPresetStore.hpp right after a preset was saved: a moment later the page may be closed. */
void duskdaf::userPresetsScanned()
{
    files().sendChanges ([] (const auto& frame) { wclap_dpf::sendToPlugin (kFile, frame.data(), frame.size()); });
}

void wclap_dpf::receiveBeforeUi (uint8_t type, const uint8_t* payload, size_t size) { receiveFrame (type, payload, size); }
void wclap_dpf::receiveFromPlugin (uint8_t type, const uint8_t* payload, size_t size) { receiveFrame (type, payload, size); }
