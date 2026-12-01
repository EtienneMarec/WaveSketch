#pragma once

#include <array>
#include <memory>
#include <vector>

namespace wavesketch
{

// Number of samples in one period of the waveform.
// A power of 2 lets an index "wrap around" with a simple bit mask (i & kTableMask).
constexpr int kTableSize = 2048;
constexpr int kTableMask = kTableSize - 1;

// The waveform as drawn by the user, values in [-1, 1].
using WaveformData = std::array<float, kTableSize>;

// Reads the table at a fractional position. phase ∈ [0, 1) covers one full period.
// Cubic Hermite interpolation (4 points): much cleaner than linear interpolation
// for a negligible cost, which reduces the "staircase" noise between two samples.
inline float readTable (const float* table, double phase) noexcept
{
    const double pos = phase * kTableSize;
    const int i = static_cast<int> (pos);
    const float f = static_cast<float> (pos - i);

    const float xm1 = table[(i - 1) & kTableMask];
    const float x0  = table[i & kTableMask];
    const float x1  = table[(i + 1) & kTableMask];
    const float x2  = table[(i + 2) & kTableMask];

    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

// Set of tables ready to be played by the audio thread.
//
// "Mipmap" anti-aliasing: a digital sound cannot contain frequencies above half the
// sample rate (Nyquist). A harmonic that goes beyond it "folds back" into a spurious,
// unmusical frequency: that is aliasing. So we prepare, by FFT, one version of the
// waveform per octave, with the harmonics that are too high removed.
// Each voice picks the version with the most harmonics that stays below Nyquist.
//
// The set is built off the audio thread and never modified afterwards: the audio thread
// can read it without a lock. To change the sound, a new set is published (TablePublisher).
class WavetableSet
{
public:
    // Level 0: 512 harmonics. Each following level keeps half as many (one octave less),
    // down to a single one (pure sine). The last level is silent: it is used when even the
    // fundamental would exceed Nyquist (extremely high note + pitch bend).
    // 512 rather than 1024: the table stays 2x oversampled, which keeps the interpolation accurate.
    static constexpr int kMaxHarmonics = 512;
    static constexpr int kNumBandLimitedLevels = 10;
    static constexpr int kNumLevels = kNumBandLimitedLevels + 1;

    // Builds the tables: DC component removal, band limiting per octave, then level
    // normalisation. The waveform passed in (the drawing on screen) is not modified.
    static std::unique_ptr<WavetableSet> create (const WaveformData& waveform);

    static constexpr int getMaxHarmonic (int level) noexcept
    {
        return level < kNumBandLimitedLevels ? (kMaxHarmonics >> level) : 0;
    }

    // Level to use for a note whose phase advances by `phaseIncrement`
    // (frequency / sample rate) at each sample.
    static int getLevelFor (double phaseIncrement) noexcept
    {
        // Harmonic h has frequency h × f: it must stay below Nyquist, i.e. h × inc ≤ 0.5.
        for (int level = 0; level < kNumBandLimitedLevels; ++level)
            if (getMaxHarmonic (level) * phaseIncrement <= 0.5)
                return level;

        return kNumLevels - 1;
    }

    const float* getLevel (int level) const noexcept
    {
        return tables.data() + static_cast<size_t> (level) * kTableSize;
    }

    // Gain applied to bring the signal peak to 1 (0 if the waveform is silent).
    float getNormalisationGain() const noexcept { return normalisationGain; }

private:
    WavetableSet() = default;

    std::vector<float> tables; // kNumLevels tables of kTableSize samples, one after the other
    float normalisationGain = 1.0f;
};

} // namespace wavesketch
