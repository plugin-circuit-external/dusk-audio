// Tape Echo 2 as module.wasm: what the original's editor reads straight from the engine goes to the page from here.

#include "../daf/readings_page.h"
#include "TapeEchoAccess.hpp"
#include "readings.h"

namespace
{
class Page final : public dusk_wclap::ReadingsPage<Readings>
{
public:
    explicit Page (DAF_NAMESPACE::Plugin& p) : ReadingsPage (kPresetFolder, kPresetExtension), plugin (&p) {}

private:
    Readings read() override
    {
        return { tapeEchoGetRecordVuLevel (plugin), tapeEchoGetRecordPeakLevel (plugin), tapeEchoGetHead1DelayMs (plugin),
                 tapeEchoGetSyncNoteOutOfRange (plugin) ? 1u : 0u };
    }

    DAF_NAMESPACE::Plugin* plugin;
};
} // namespace

std::unique_ptr<wclap_dpf::PageExtension> wclap_dpf::createPageExtension (DAF_NAMESPACE::Plugin& plugin) { return std::make_unique<Page> (plugin); }
