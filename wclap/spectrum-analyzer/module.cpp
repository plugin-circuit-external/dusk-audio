// Spectrum Analyzer as module.wasm: the original's processor, wrapped by the kit's plugin.cpp.

#include "PluginProcessor.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include "DuskBlockGuard.hpp"
#include "frames.h"

#include <cstring>

using namespace spectrum_frames;

namespace
{
/** A sample that isn't a finite number would stay in the loudness and the RMS value for good. */
struct GuardedPlugin final : SpectrumAnalyzerProcessor
{
    using SpectrumAnalyzerProcessor::processBlock;

    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override
    {
        duskaudio::BlockGuard<2>::output (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples());
        SpectrumAnalyzerProcessor::processBlock (buffer, midi);
    }
};

juce::PropertiesFile::Options getSettings()
{
    juce::PropertiesFile::Options options; // as in the original's ScalableEditorHelper.h
    options.applicationName = "DuskAudio";
    options.filenameSuffix = ".settings";
    options.folderName = "DuskAudio";
    options.osxLibrarySubFolder = "Application Support";
    return options;
}

struct Page final : wclap_juce::PageExtension
{
    void opened() override { justOpened = true; }

    void receive (juce::AudioProcessor&, std::uint8_t type, const void* payload, std::size_t numBytes) override
    {
        Size wanted {};
        if (type != kSize || numBytes != sizeof (wanted))
            return;
        std::memcpy (&wanted, payload, sizeof (wanted));
        if (wanted == size || wanted.width < 1 || wanted.height < 1 || wanted.width > 3840 || wanted.height > 2160)
            return;
        size = wanted;
        settings.setValue (widthKey, size.width);
        settings.setValue (heightKey, size.height);
        settings.saveIfNeeded();
    }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        auto& p = static_cast<SpectrumAnalyzerProcessor&> (processor);

        if (justOpened && size.width > 0 && size.height > 0)
            send (kSize, &size, sizeof (size));

        const auto rate = p.getSampleRate();
        if (rate > 0.0 && (justOpened || rate != sentRate))
        {
            send (kSampleRate, &rate, sizeof (rate));
            sentRate = rate;
        }

        SpectrumAnalyzerProcessor::Readings now;
        now.correlation = p.getCorrelation();
        now.truePeakL = p.getTruePeakL();
        now.truePeakR = p.getTruePeakR();
        now.clipped = p.hasClipped() ? 1 : 0;
        now.momentary = p.getMomentaryLUFS();
        now.shortTerm = p.getShortTermLUFS();
        now.integrated = p.getIntegratedLUFS();
        now.range = p.getLoudnessRange();
        now.outputLevelL = p.getOutputLevelL();
        now.outputLevelR = p.getOutputLevelR();
        now.rms = p.getRmsLevel();
        if (justOpened || std::memcmp (&now, &sent, sizeof (now)) != 0)
        {
            send (kReadings, &now, sizeof (now));
            sent = now;
        }

        const auto count = p.getFFTProcessor().readMono (samples.data(), (int) samples.size());
        if (count > 0 && ! justOpened) // what had piled up without a page is old
            send (kSamples, samples.data(), (size_t) count * sizeof (float));

        justOpened = false;
    }

private:
    static constexpr const char *widthKey = "Spectrum Analyzer_windowWidth", *heightKey = "Spectrum Analyzer_windowHeight";

    juce::PropertiesFile settings { getSettings() };
    Size size { settings.getIntValue (widthKey), settings.getIntValue (heightKey) };
    SpectrumAnalyzerProcessor::Readings sent;
    std::array<float, 16384> samples {};
    double sentRate = 0.0;
    bool justOpened = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

juce::AudioProcessor* createGuardedPlugin() { return new GuardedPlugin(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_AUDIO_EFFECT, CLAP_PLUGIN_FEATURE_ANALYZER, CLAP_PLUGIN_FEATURE_STEREO, nullptr };

    static const PluginInfo info {
        "com.dusk-audio.spectrum-analyzer", // the original has no CLAP build: formed as in cmake/ClapDefaults.cmake
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://dusk-audio.github.io/plugins/spectrum-analyzer",
        JucePlugin_VersionString,
        JucePlugin_Desc,
        features,
        "/ui/index.html",
        900,
        600
    };

    return info;
}
