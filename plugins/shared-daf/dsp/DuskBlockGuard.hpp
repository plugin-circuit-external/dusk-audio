// Copyright (C) 2026 Valentin Ackva (Plugin Circuit), GNU GPL v3.0 or later.
// Keeps bad samples out of an engine with memory, and loud ones out of the host: a sample that isn't a finite number becomes 0,
// the rest stays below 100 (+40 dBFS) on the way in and out. Below that nothing changes, bit for bit.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace duskaudio
{
template <int kChannels>
class BlockGuard
{
public:
    // Not on the audio thread.
    void prepare(int maxBlockSize)
    {
        for (auto& channel : copies)
            channel.assign((size_t)std::max(1, maxBlockSize), 0.0f);
    }

    // The checked input. The host's own buffers stay as they are.
    const float* const* input(const float* const* source, int numChannels, int numSamples) noexcept
    {
        for (int c = 0; c < std::min(numChannels, kChannels); ++c)
        {
            pointers[c] = copies[c].data();
            for (int i = 0; i < numSamples; ++i)
                copies[c][(size_t)i] = isFinite(source[c][i]) ? limited(source[c][i]) : 0.0f;
        }
        return pointers;
    }

    // Returns false if the engine has to be reset, as its output wasn't finite.
    static bool output(float* const* samples, int numChannels, int numSamples) noexcept
    {
        bool allFinite = true;
        for (int c = 0; c < numChannels; ++c)
            for (int i = 0; i < numSamples; ++i)
            {
                const bool finite = isFinite(samples[c][i]);
                allFinite = allFinite && finite;
                samples[c][i] = finite ? limited(samples[c][i]) : 0.0f;
            }
        return allFinite;
    }

private:
    // Also right with -ffast-math.
    static bool isFinite(float value) noexcept
    {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &value, sizeof(bits));
        return (bits & 0x7f800000u) != 0x7f800000u;
    }

    static float limited(float value) noexcept
    {
        constexpr float ceiling = 99.99999f;
        return std::min(std::max(value, -ceiling), ceiling);
    }

    std::vector<float> copies[kChannels];
    const float* pointers[kChannels] {};
};
} // namespace duskaudio
