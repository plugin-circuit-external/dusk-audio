// 4K EQ 2 as module.wasm: what the original's editor reads straight from the engine goes to the page from here.

#include "plugin.h"

#include "../daf/user_files.h"
#include "FourKEQAccess.hpp"
#include "FourKEQDSP.hpp"
#include "FourKEQParams.hpp"
#include "frames.h"

#include <array>

using namespace fourk_frames;

namespace
{
class Page final : public wclap_dpf::PageExtension
{
public:
    explicit Page (DAF_NAMESPACE::Plugin& p) : plugin (p) {}

    void opening (const Send& send) override
    {
        files.sendAll ([&] (const auto& frame) { send (kFile, frame.data(), frame.size()); });
        showsPre = false; // until the new page asks
        sentRate = 0.0;
        sendRate (send);
    }

    void opened (const Send&) override
    {
        sentPeaks.fill (-1.0f);
        sentSpectrum.fill (0.0f);
    }

    void receive (uint8_t type, const uint8_t* payload, size_t size, const Send&) override
    {
        if (type == kFile)
            files.receive (payload, size);
        else if (type == kSpectrum && size == 1)
            showsPre = payload[0] != 0;
    }

    void update (const Send& send) override
    {
        sendRate (send);

        const std::array<float, 4> peaks { fourKEQGetInputPeakL (&plugin), fourKEQGetInputPeakR (&plugin), fourKEQGetOutputPeakL (&plugin), fourKEQGetOutputPeakR (&plugin) };
        if (peaks != sentPeaks)
            send (kPeaks, peaks.data(), sizeof (peaks));
        sentPeaks = peaks;

        std::array<float, kSpectrumSize> spectrum;
        (showsPre ? fourKEQGetPreSpectrum (&plugin) : fourKEQGetPostSpectrum (&plugin))->snapshot (spectrum.data(), kSpectrumSize);
        if (spectrum != sentSpectrum)
            send (kSpectrum, spectrum.data(), sizeof (spectrum));
        sentSpectrum = spectrum;
    }

private:
    void sendRate (const Send& send)
    {
        const auto rate = plugin.getSampleRate();
        if (rate != sentRate)
            send (kSampleRate, &rate, sizeof (rate));
        sentRate = rate;
    }

    DAF_NAMESPACE::Plugin& plugin;
    dusk_wclap::UserFiles files { std::string ("/presets") + kPresetFolder, kPresetExtension };
    double sentRate = 0.0;
    bool showsPre = false;
    std::array<float, 4> sentPeaks {};
    std::array<float, kSpectrumSize> sentSpectrum {};
};
} // namespace

std::unique_ptr<wclap_dpf::PageExtension> wclap_dpf::createPageExtension (DAF_NAMESPACE::Plugin& plugin) { return std::make_unique<Page> (plugin); }
