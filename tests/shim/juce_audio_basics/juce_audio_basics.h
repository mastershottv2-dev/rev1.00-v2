// Minimalny SHIM JUCE na potrzeby testow offline silnika DSP.
// Nie jest czescia wtyczki — sluzy tylko do skompilowania Source/DSP.h
// bez pobierania calego JUCE (w sandboxie nie ma na to miejsca/czasu).
// Implementuje dokladnie to, czego uzywa DSP.h: jlimit/jmax/jmin, MathConstants,
// ignoreUnused i AudioBuffer<float>.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <vector>

namespace juce {

template <typename T> constexpr T jlimit (T lo, T hi, T v) noexcept { return v < lo ? lo : (v > hi ? hi : v); }
template <typename T> constexpr T jmax  (T a, T b) noexcept { return a > b ? a : b; }
template <typename T> constexpr T jmin  (T a, T b) noexcept { return a < b ? a : b; }
template <typename T> constexpr void ignoreUnused (T&&) noexcept {}

template <typename T> struct MathConstants
{
    static constexpr T pi     = (T) 3.141592653589793238L;
    static constexpr T twoPi  = (T) 6.283185307179586477L;
    static constexpr T halfPi = (T) 1.570796326794896619L;
};

template <typename Type>
class AudioBuffer
{
public:
    AudioBuffer() = default;
    AudioBuffer (int numChannels, int numSamples) { setSize (numChannels, numSamples); }

    void setSize (int numChannels, int numSamples, bool keepExisting = false,
                  bool clearExtraSpace = false, bool avoidRealloc = false)
    {
        (void) keepExisting; (void) avoidRealloc;
        const std::size_t newSize = (std::size_t) jmax (1, numChannels) * (std::size_t) jmax (1, numSamples);
        if (channels.size() != (std::size_t) jmax (1, numChannels))
            channels.assign ((std::size_t) jmax (1, numChannels), std::vector<Type>());
        for (auto& c : channels)
            c.resize ((std::size_t) jmax (1, numSamples), (Type) 0);
        if (clearExtraSpace || ! keepExisting)
            clear();
        (void) newSize;
        numCh = jmax (1, numChannels);
        numSmp = jmax (1, numSamples);
    }

    void clear() noexcept
    {
        for (auto& c : channels)
            std::fill (c.begin(), c.end(), (Type) 0);
    }

    int getNumChannels() const noexcept { return numCh; }
    int getNumSamples()  const noexcept { return numSmp; }

    Type* getWritePointer (int ch) noexcept { return channels[(std::size_t) ch].data(); }
    const Type* getReadPointer (int ch) const noexcept { return channels[(std::size_t) ch].data(); }

    void copyFrom (int destChannel, int destStartSample, const AudioBuffer& source,
                   int sourceChannel, int sourceStartSample, int numSamples)
    {
        std::memcpy (getWritePointer (destChannel) + destStartSample,
                     source.getReadPointer (sourceChannel) + sourceStartSample,
                     (std::size_t) numSamples * sizeof (Type));
    }

    Type getMagnitude (int ch, int startSample, int numSamples) const noexcept
    {
        Type m = 0;
        const Type* p = getReadPointer (ch) + startSample;
        for (int i = 0; i < numSamples; ++i)
            m = jmax (m, (Type) std::abs (p[i]));
        return m;
    }

    Type getMagnitude (int startSample, int numSamples) const noexcept
    {
        Type m = 0;
        for (int ch = 0; ch < numCh; ++ch)
            m = jmax (m, getMagnitude (ch, startSample, numSamples));
        return m;
    }

private:
    std::vector<std::vector<Type>> channels;
    int numCh = 0, numSmp = 0;
};

} // namespace juce
