// The module's half of readings.h
#pragma once

#include "plugin.h"

#include "readings.h"

namespace dusk_wclap
{
template <typename Readings>
class ReadingsPage : public wclap_dpf::PageExtension
{
    static_assert (fitsAFrame<Readings>);

public:
    ReadingsPage (const char* folder, const char* extension) : files (std::string ("/presets/DuskAudio/") + folder + "/presets", extension) {}

    void opening (const Send& send) override
    {
        files.sendAll ([&] (const auto& frame) { send (kFile, frame.data(), frame.size()); });
        sendReadings (send, true); // the editor starts with them
    }

    void receive (uint8_t type, const uint8_t* payload, size_t size, const Send&) override
    {
        if (type == kFile)
            files.receive (payload, size);
    }

    void update (const Send& send) override { sendReadings (send, false); }

protected:
    /** Main thread, while the audio thread runs. */
    virtual Readings read() = 0;

private:
    void sendReadings (const Send& send, bool always)
    {
        const auto now = read();
        if (always || std::memcmp (&now, &sent, sizeof (now)) != 0)
            send (kReadings, &now, sizeof (now));
        std::memcpy (&sent, &now, sizeof (now));
    }

    UserFiles files;
    Readings sent {};
};
} // namespace dusk_wclap
