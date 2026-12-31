// The page's half of readings.h, for one file of the editor only: it defines the kit's two functions.
// Before it: link(), a dusk_wclap::ReadingsLink; receiveOwn (type, payload, size) for the plugin's own frames; and, if something has to
// happen with new readings, the macro DUSK_READINGS_ARRIVED.
#pragma once

#include <emscripten/eventloop.h>

void wclap_dpf::receiveFromPlugin (uint8_t type, const uint8_t* payload, size_t size)
{
    if (! link().receive (type, payload, size))
        receiveOwn (type, payload, size);
   #ifdef DUSK_READINGS_ARRIVED
    else if (type == dusk_wclap::kReadings)
        DUSK_READINGS_ARRIVED;
   #endif
}

void wclap_dpf::receiveBeforeUi (uint8_t type, const uint8_t* payload, size_t size)
{
    receiveFromPlugin (type, payload, size);

    static const auto started = emscripten_set_interval ([] (void*)
    {
        link().sendFiles ([] (uint8_t frameType, const void* data, size_t numBytes) { wclap_dpf::sendToPlugin (frameType, data, numBytes); });
    }, 250.0, nullptr);
    (void) started;
}
