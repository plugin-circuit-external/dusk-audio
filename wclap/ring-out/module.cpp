// Ring Out as module.wasm: what the original's editor reads straight from the engine goes to the page from here. Its edits come back as
// the plugin's own state "edit".

#include "../daf/readings_page.h"
#include "RingOutAccess.hpp"
#include "frames.h"

namespace
{
class Page final : public dusk_wclap::ReadingsPage<Readings>
{
public:
    explicit Page (DAF_NAMESPACE::Plugin& p) : ReadingsPage (kPresetFolder, kPresetExtension), dsp (*ringOutGetDSP (&p)) {}

    void opening (const Send& send) override
    {
        sendTable (send);
        ReadingsPage::opening (send);
        sentSequence = 0;
    }

    void update (const Send& send) override
    {
        if (dsp.tableVersion() != tableVersion)
            sendTable (send);
        ReadingsPage::update (send);

        if (const auto sequence = dsp.spectrumSequence(); sequence != sentSequence && dsp.copySpectrum (spectrum))
        {
            send (kSpectrum, &spectrum, EngineAccess::numBytes (spectrum));
            sentSequence = sequence;
        }
    }

private:
    Readings read() override
    {
        auto r = EngineAccess::read (dsp);
        r.tableVersion = tableVersion; // of the table the page has
        return r;
    }

    void sendTable (const Send& send)
    {
        tableVersion = dsp.tableVersion(); // first: a change from now on is sent again
        duskaudio::ringout::FilterTable table;
        dsp.getTable (table);
        send (kTable, &table, sizeof (table));
    }

    duskaudio::RingOutDSP& dsp;
    duskaudio::RingOutSpectrumFrame spectrum {};
    unsigned tableVersion = 0, sentSequence = 0;
};
} // namespace

std::unique_ptr<wclap_dpf::PageExtension> wclap_dpf::createPageExtension (DAF_NAMESPACE::Plugin& plugin) { return std::make_unique<Page> (plugin); }
