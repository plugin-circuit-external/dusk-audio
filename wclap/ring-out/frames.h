#pragma once

#include "../daf/readings.h"
#include "RingOutDSP.hpp"

/** The engine's atomics that its status(), meters and spectrum are made of. */
struct Readings
{
    uint32_t setupTimer, addTimer, ringUncovered;
    int32_t lastEngagedRow;
    uint32_t engagementCount, tableVersion;
    float sampleRate;
    int32_t fftSize;
    float inPeakDb[2], outPeakDb[2];
};

/** Module to page. The table goes out before the readings that have its version. */
enum OwnFrame : uint8_t
{
    kTable = dusk_wclap::kFirstOwn, // ringout::FilterTable
    kSpectrum                       // RingOutSpectrumFrame, up to its last bin
};

constexpr const char *kPresetFolder = "RingOut", *kPresetExtension = ".ropreset";

namespace duskaudio
{
/** The engine declares this friend for its tests. Here it copies the display's side of an engine into one that never plays. */
struct RingOutDSPTestAccess
{
    static Readings read (const RingOutDSP& dsp) noexcept
    {
        Readings r {};
        r.setupTimer = dsp.setupTimer_.load (std::memory_order_acquire);
        r.addTimer = dsp.addTimer_.load (std::memory_order_acquire);
        r.ringUncovered = dsp.ringUncovered_.load (std::memory_order_acquire) ? 1 : 0;
        r.engagementCount = dsp.engagementCount_.load (std::memory_order_acquire); // before its row, as in status()
        r.lastEngagedRow = dsp.lastEngagedRow_.load (std::memory_order_relaxed);
        r.sampleRate = dsp.sampleRateShared_.load (std::memory_order_acquire);
        r.fftSize = dsp.fftSizeShared_.load (std::memory_order_acquire);
        for (int channel = 0; channel < 2; ++channel)
        {
            r.inPeakDb[channel] = dsp.inputPeakDb (channel);
            r.outPeakDb[channel] = dsp.outputPeakDb (channel);
        }
        return r;
    }

    static void write (RingOutDSP& dsp, const Readings& r) noexcept
    {
        dsp.setupTimer_ = r.setupTimer;
        dsp.addTimer_ = r.addTimer;
        dsp.ringUncovered_ = r.ringUncovered != 0;
        dsp.engagementCount_ = r.engagementCount;
        dsp.lastEngagedRow_ = r.lastEngagedRow;
        dsp.sampleRateShared_ = r.sampleRate;
        dsp.fftSizeShared_ = r.fftSize;
        dsp.tableVersion_ = r.tableVersion;
        for (int channel = 0; channel < 2; ++channel)
        {
            dsp.inPeakDb_[channel] = r.inPeakDb[channel];
            dsp.outPeakDb_[channel] = r.outPeakDb[channel];
        }
    }

    static void write (RingOutDSP& dsp, const ringout::FilterTable& table) noexcept { dsp.shared_ = table; }

    static size_t numBytes (const RingOutSpectrumFrame& frame) noexcept { return RingOutDSP::spectrumBytesFor (frame.bins); }

    static void write (RingOutDSP& dsp, const RingOutSpectrumFrame& frame) noexcept { dsp.spectrum_.store (frame, numBytes (frame)); }
};
} // namespace duskaudio

using EngineAccess = duskaudio::RingOutDSPTestAccess;
