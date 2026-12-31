// The page's half of Ring Out beside the original's RingOutUI.cpp: that gets an engine of its own, which never plays and shows what the
// module's engine sends.

#include "editor.h"

#include "RingOutAccess.hpp"
#include "frames.h"

#include <cstdlib>

namespace
{
duskaudio::RingOutDSP& engine()
{
    static duskaudio::RingOutDSP instance;
    return instance;
}

dusk_wclap::ReadingsLink<Readings>& link()
{
    static dusk_wclap::ReadingsLink<Readings> instance { kPresetFolder, kPresetExtension };
    return instance;
}

void receiveOwn (uint8_t type, const uint8_t* payload, size_t size)
{
    if (duskaudio::ringout::FilterTable table; type == kTable && size == sizeof (table))
    {
        std::memcpy (&table, payload, sizeof (table));
        EngineAccess::write (engine(), table);
    }
    else if (type == kSpectrum && size >= offsetof (duskaudio::RingOutSpectrumFrame, db) && size <= sizeof (duskaudio::RingOutSpectrumFrame))
    {
        static duskaudio::RingOutSpectrumFrame frame;
        std::memcpy (&frame, payload, size);
        if (frame.bins >= 0 && frame.bins <= frame.kMaxBins && EngineAccess::numBytes (frame) == size)
            EngineAccess::write (engine(), frame);
    }
}

void receiveReadings()
{
    const auto& now = link().readings;
    EngineAccess::write (engine(), now);
    if (now.sampleRate > 0.0f)
        wclap_dpf::setSampleRate (now.sampleRate);
}
} // namespace

#define DUSK_READINGS_ARRIVED receiveReadings()
#include "../daf/readings_editor.h"

duskaudio::RingOutDSP* ringOutGetDSP (void*) noexcept { return &engine(); }
