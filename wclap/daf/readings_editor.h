// The page's half of readings.h, for one file of the editor only: it defines the kit's two functions and the preset store's.
// Before it: link(), a dusk_wclap::ReadingsLink; receiveOwn (type, payload, size) for the plugin's own frames; and, if something has to
// happen with new readings, the macro DUSK_READINGS_ARRIVED.
#pragma once

#include "DuskUserPresetStore.hpp"

void wclap_dpf::receiveFromPlugin (uint8_t type, const uint8_t* payload, size_t size)
{
    if (! link().receive (type, payload, size))
        receiveOwn (type, payload, size);
   #ifdef DUSK_READINGS_ARRIVED
    else if (type == dusk_wclap::kReadings)
        DUSK_READINGS_ARRIVED;
   #endif
}

void wclap_dpf::receiveBeforeUi (uint8_t type, const uint8_t* payload, size_t size) { receiveFromPlugin (type, payload, size); }

/** Called by DuskUserPresetStore.hpp right after a preset was saved: a moment later the page may be closed. */
void duskdaf::userPresetsScanned()
{
    link().sendFiles ([] (uint8_t type, const void* data, size_t size) { wclap_dpf::sendToPlugin (type, data, size); });
}
