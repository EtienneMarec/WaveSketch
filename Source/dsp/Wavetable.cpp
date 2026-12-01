#include "Wavetable.h"

#include <juce_dsp/juce_dsp.h>

#include <algorithm>
#include <cmath>

namespace wavesketch
{

namespace
{
    constexpr int kFftOrder = 11;
    static_assert ((1 << kFftOrder) == kTableSize);
}

std::unique_ptr<WavetableSet> WavetableSet::create (const WaveformData& waveform)
{
    std::unique_ptr<WavetableSet> set (new WavetableSet());
    set->tables.assign (static_cast<size_t> (kNumLevels) * kTableSize, 0.0f);

    const juce::dsp::FFT fft (kFftOrder);

    // 1. Spectrum of the waveform: spectrum[2k] and spectrum[2k + 1] = real and imaginary parts
    //    of harmonic k (k = 0 .. 1024).
    std::vector<float> spectrum (2 * kTableSize, 0.0f);
    std::copy (waveform.begin(), waveform.end(), spectrum.begin());
    fft.performRealOnlyForwardTransform (spectrum.data(), true);

    // 2. DC removal: harmonic 0 is the average value of the curve.
    //    A permanent offset is not audible but wastes headroom and can cause clicks.
    spectrum[0] = 0.0f;
    spectrum[1] = 0.0f;

    // 3. One table per octave: keep harmonics 1..maxHarmonic, clear the others,
    //    then inverse FFT to get back to a waveform.
    std::vector<float> work (2 * kTableSize);

    for (int level = 0; level < kNumBandLimitedLevels; ++level)
    {
        const int maxHarmonic = getMaxHarmonic (level);

        std::fill (work.begin(), work.end(), 0.0f);
        std::copy (spectrum.begin(), spectrum.begin() + 2 * (maxHarmonic + 1), work.begin());
        fft.performRealOnlyInverseTransform (work.data());

        std::copy (work.begin(), work.begin() + kTableSize,
                   set->tables.begin() + static_cast<std::ptrdiff_t> (level) * kTableSize);
    }

    // 4. Normalisation: the peak of the richest version is brought to 1. The same gain is
    //    applied to every octave so the volume stays constant from one note to the next.
    const auto level0 = set->tables.begin();
    float peak = 0.0f;
    std::for_each (level0, level0 + kTableSize, [&peak] (float v) { peak = std::max (peak, std::abs (v)); });

    // Gain capped at +40 dB: an almost flat drawing stays quiet instead of bringing
    // invisible irregularities up to full volume.
    constexpr float maxGain = 100.0f;
    set->normalisationGain = peak > 1.0e-6f ? std::min (1.0f / peak, maxGain) : 0.0f;

    for (auto& v : set->tables)
        v *= set->normalisationGain;

    return set;
}

} // namespace wavesketch
