/*
    The editor of Spectrum Analyzer as ui.wasm: the original's, on the original's processor, which gets no audio
    here. The kit's bridge carries parameters and state between it and the module, frames.h has the rest.

    The exports at the end are called from webclap-ui.js.
*/

#include <emscripten.h>

#include <wclap_juce/editor.h>
#include <wclap_juce/editor_bridge.h>

#include "PluginProcessor.h"

#include "WebFonts.h"
#include "frames.h"

#include <cstring>
#include <vector>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

EM_JS (void, wclap_js_send, (const void* data, int size), {
    const host = Module["webclapHost"];
    if (host && host.send) host.send (HEAPU8.slice (data, data + size));
});

using namespace spectrum_frames;

namespace
{
struct App
{
    std::unique_ptr<juce::ScopedJuceInitialiser_GUI> juce;
    std::unique_ptr<juce::AudioProcessor> processor;
    std::unique_ptr<juce::webclap::ProcessorBridge> bridge;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    juce::Point<int> size;
    bool greeted = false; // the size before that is the default, not the user's
};

App* app = nullptr;

void sendToHost (const void* data, size_t size) { wclap_js_send (data, (int) size); }

/** What isn't a parameter or the state, see frames.h. */
struct Extras
{
    explicit Extras (juce::AudioProcessor& p) : processor (static_cast<SpectrumAnalyzerProcessor&> (p)) {}

    void receive (juce::uint8 type, const juce::uint8* data, size_t numBytes)
    {
        if (double rate = 0.0; type == kSampleRate && numBytes == sizeof (rate))
        {
            std::memcpy (&rate, data, sizeof (rate));
            if (rate >= 1000.0 && rate <= 1.0e6)
            {
                processor.setRateAndBufferSizeDetails (rate, 512);
                processor.prepareToPlay (rate, 512);
            }
        }
        else if (type == kReadings && numBytes == sizeof (processor.readings))
        {
            std::memcpy (&processor.readings, data, numBytes);
        }
        else if (type == kSamples && numBytes % sizeof (float) == 0)
        {
            samples.resize (numBytes / sizeof (float));
            std::memcpy (samples.data(), data, numBytes);
            processor.getFFTProcessor().pushSamples (samples.data(), samples.data(), (int) samples.size());
        }
        else if (Size size {}; type == kSize && numBytes == sizeof (size))
        {
            std::memcpy (&size, data, sizeof (size));
            app->editor->setSize (juce::jlimit (720, 3840, size.width), juce::jlimit (480, 2160, size.height));
        }
    }

    SpectrumAnalyzerProcessor& processor;
    std::vector<float> samples;
};

std::unique_ptr<Extras> extras;

void reportSize()
{
    if (const juce::Point size { app->editor->getWidth(), app->editor->getHeight() }; size != app->size)
    {
        app->size = size;
        app->bridge->sendResize (size.x, size.y);
        const Size stored { size.x, size.y };
        if (app->greeted)
            app->bridge->sendPluginFrame (kSize, &stored, sizeof (stored));
    }
}
} // namespace

extern "C"
{
EMSCRIPTEN_KEEPALIVE void wclap_ui_set_screen (int width, int height)
{
    juce::webclap::setScreenSize (width, height);
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_init (double pixelRatio)
{
    if (app != nullptr)
        return 1;

    app = new App();

    juce::webclap::registerFont (WebFonts::LiberationSansRegular_ttf, (size_t) WebFonts::LiberationSansRegular_ttfSize, true);
    juce::webclap::registerFont (WebFonts::LiberationSansBold_ttf, (size_t) WebFonts::LiberationSansBold_ttfSize);
    juce::webclap::setDesktop (16, 16, pixelRatio);

    app->juce = std::make_unique<juce::ScopedJuceInitialiser_GUI>();

    app->processor.reset (createPluginFilter());
    extras = std::make_unique<Extras> (*app->processor);
    app->bridge = std::make_unique<juce::webclap::ProcessorBridge> (*app->processor, sendToHost);
    app->bridge->onPluginFrame = [] (juce::uint8 type, const juce::uint8* data, size_t size) { extras->receive (type, data, size); };
    app->editor.reset (app->processor->createEditorIfNeeded());

    app->editor->setTopLeftPosition (0, 0);
    juce::webclap::setDesktop (app->editor->getWidth(), app->editor->getHeight(), pixelRatio);
    app->editor->addToDesktop (0);
    app->editor->setVisible (true);
    reportSize();
    app->bridge->sendHello();
    app->greeted = true;
    return 1;
}

/** Returns the number of dirty rectangles to copy to the canvas. */
EMSCRIPTEN_KEEPALIVE int wclap_ui_frame (double timeMs)
{
    if (app == nullptr)
        return 0;

    const auto changed = juce::webclap::tick (timeMs);
    app->bridge->flush();
    reportSize();
    return changed ? (int) juce::webclap::getDirtyRects().size() : 0;
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_set_desktop (int width, int height, double pixelRatio)
{
    juce::webclap::setDesktop (width, height, pixelRatio);
}

EMSCRIPTEN_KEEPALIVE const uint8_t* wclap_ui_framebuffer() { return juce::webclap::getFramebuffer(); }
EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_width()      { return juce::webclap::getFramebufferWidth(); }
EMSCRIPTEN_KEEPALIVE int wclap_ui_framebuffer_height()     { return juce::webclap::getFramebufferHeight(); }

/** x, y, width, height per rectangle, physical pixels. */
EMSCRIPTEN_KEEPALIVE const int* wclap_ui_dirty_rects()
{
    return reinterpret_cast<const int*> (juce::webclap::getDirtyRects().data());
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_mouse (int type, float x, float y, int buttons, int modifiers)
{
    juce::webclap::mouse ((juce::webclap::MouseEventType) type, x, y, buttons, modifiers);
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_wheel (float x, float y, float deltaX, float deltaY, int isSmooth, int modifiers)
{
    return juce::webclap::wheel (x, y, deltaX, deltaY, isSmooth != 0, modifiers) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE int wclap_ui_key (int isDown, int keyCode, int textCharacter, int modifiers)
{
    return juce::webclap::key (isDown != 0, keyCode, (juce::juce_wchar) textCharacter, modifiers) ? 1 : 0;
}

EMSCRIPTEN_KEEPALIVE void wclap_ui_focus (int hasFocus) { juce::webclap::focus (hasFocus != 0); }

EMSCRIPTEN_KEEPALIVE void wclap_ui_clipboard (const char* utf8)
{
    juce::webclap::setClipboardText (juce::String::fromUTF8 (utf8));
}

/** A protocol frame from the DSP side (relayed by the host). */
EMSCRIPTEN_KEEPALIVE void wclap_ui_receive (const uint8_t* data, int size)
{
    if (app != nullptr)
        app->bridge->receive (data, (size_t) size);
}

/** Parameter list as JSON, for test hosts that have no DSP module to ask. Not part of the protocol. */
EMSCRIPTEN_KEEPALIVE const char* wclap_ui_describe()
{
    static std::string json;

    if (app == nullptr)
        return "[]";

    juce::Array<juce::var> list;

    for (auto* parameter : app->processor->getParameters())
    {
        auto* object = new juce::DynamicObject();
        object->setProperty ("id", (juce::int64) juce::webclap::ProcessorBridge::clapIdFor (*parameter));
        object->setProperty ("name", parameter->getName (64));
        object->setProperty ("value", parameter->getValue());
        object->setProperty ("text", parameter->getCurrentValueAsText());
        list.add (juce::var (object));
    }

    json = juce::JSON::toString (juce::var (list), true).toStdString();
    return json.c_str();
}

/** Display text for a normalised value, for the same test hosts. */
EMSCRIPTEN_KEEPALIVE const char* wclap_ui_value_text (uint32_t clapId, double value)
{
    static std::string text;

    if (app == nullptr)
        return "";

    if (auto* parameter = app->bridge->findParameter (clapId))
        text = parameter->getText ((float) value, 32).toStdString();
    else
        text.clear();

    return text.c_str();
}
}
