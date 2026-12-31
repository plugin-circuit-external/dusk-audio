/*
    What most of the DAF plugins need beside the parameters: readings that the original's editor takes straight from the engine, as one
    struct without gaps, and the user's presets.
*/

#pragma once

#include "user_files.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>

namespace dusk_wclap
{
enum FrameType : uint8_t
{
    kFile = 64, // both ways, see user_files.h
    kReadings,  // module to page: the struct
    kFirstOwn   // a plugin's own from here
};

template <typename Readings>
constexpr bool fitsAFrame = std::is_trivially_copyable_v<Readings> && std::is_standard_layout_v<Readings>;

#ifdef __EMSCRIPTEN__

/** The page's half. The editor's access functions read `readings`. */
template <typename Readings>
class ReadingsLink
{
    static_assert (fitsAFrame<Readings>);

public:
    /** folder: as in userPresetDirectory() of DuskUserPresetStore.hpp */
    ReadingsLink (const char* folder, const char* extension)
        : files (std::string (std::getenv ("HOME")) + "/.config/DuskAudio/" + folder + "/presets", extension) {}

    bool receive (uint8_t type, const uint8_t* payload, size_t size)
    {
        if (type == kFile)
            files.receive (payload, size);
        else if (type == kReadings && size == sizeof (Readings))
            std::memcpy (&readings, payload, size);
        else
            return false;
        return true;
    }

    /** send (type, data, size) */
    template <typename Send>
    void sendFiles (Send&& send)
    {
        files.sendChanges ([&] (const auto& frame) { send (kFile, frame.data(), frame.size()); });
    }

    Readings readings {};

private:
    UserFiles files;
};

#endif
} // namespace dusk_wclap
