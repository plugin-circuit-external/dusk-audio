// The page's half of Tape Echo 2 beside the original's TapeEchoUI.cpp: the functions through which that reads the engine in the same
// process, here with what the module sends.

#include "editor.h"

#include "../daf/readings.h"
#include "TapeEchoAccess.hpp"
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

float tapeEchoGetRecordVuLevel (void*) noexcept { return link().readings.recordVu; }
float tapeEchoGetRecordPeakLevel (void*) noexcept { return link().readings.recordPeak; }
float tapeEchoGetHead1DelayMs (void*) noexcept { return link().readings.head1DelayMs; }
bool tapeEchoGetSyncNoteOutOfRange (void*) noexcept { return link().readings.syncNoteOutOfRange != 0; }
