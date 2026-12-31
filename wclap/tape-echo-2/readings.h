#pragma once

#include <cstdint>

/** What Tape Echo 2's editor shows of the engine. */
struct Readings
{
    float recordVu, recordPeak;
    float head1DelayMs;
    uint32_t syncNoteOutOfRange; // 0 or 1: the note is too long or too short for the tape's speed
};

constexpr const char *kPresetFolder = "TapeEcho2", *kPresetExtension = ".tepreset";
