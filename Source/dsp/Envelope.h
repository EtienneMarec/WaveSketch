#pragma once

#include <algorithm>
#include <cmath>

namespace wavesketch
{

// Envelope coefficients, computed once per block and shared by every voice.
struct EnvelopeParams
{
    float attackIncrement = 1.0f; // linear rise per sample
    float decayCoef = 0.0f;       // exponential approach factor towards the sustain level
    float sustain = 1.0f;         // sustain level (0..1)
    float sustainSmoothing = 1.0f; // how fast the level follows a change of sustain
    float releaseCoef = 0.0f;     // exponential decay factor

    static EnvelopeParams compute (double sampleRate, float attackSec, float decaySec,
                                   float sustainLevel, float releaseSec) noexcept
    {
        const auto samples = [sampleRate] (float seconds)
        {
            return std::max (1.0, static_cast<double> (seconds) * sampleRate);
        };

        EnvelopeParams p;
        p.attackIncrement = static_cast<float> (1.0 / samples (attackSec));
        // Decay: the distance to the sustain level is divided by 1000 (-60 dB) in `decaySec` seconds.
        p.decayCoef = static_cast<float> (std::exp (std::log (1.0e-3) / samples (decaySec)));
        p.sustain = std::clamp (sustainLevel, 0.0f, 1.0f);
        // ~10 ms to follow a change of sustain: avoids a click when it is automated.
        p.sustainSmoothing = static_cast<float> (1.0 - std::exp (-1.0 / samples (0.01f)));
        // Release: the level falls to 1/10000 (-80 dB) in `releaseSec` seconds.
        p.releaseCoef = static_cast<float> (std::exp (std::log (1.0e-4) / samples (releaseSec)));
        return p;
    }
};

// ADSR envelope (Attack, Decay, Sustain, Release): shapes the volume of a note over time.
// Linear attack, exponential decay and release (more natural to the ear).
// Every stage starts from the current level: retriggering a note or changing a setting never
// makes the volume jump, so it never clicks.
class Envelope
{
public:
    enum class Stage { idle, attack, decay, sustain, release };

    void noteOn() noexcept   { stage = Stage::attack; }
    void noteOff() noexcept  { if (stage != Stage::idle) stage = Stage::release; }
    void reset() noexcept    { stage = Stage::idle; level = 0.0f; }

    bool isActive() const noexcept   { return stage != Stage::idle; }
    bool isReleasing() const noexcept { return stage == Stage::release; }
    float getLevel() const noexcept  { return level; }
    Stage getStage() const noexcept  { return stage; }

    float next (const EnvelopeParams& p) noexcept
    {
        switch (stage)
        {
            case Stage::idle:
                break;

            case Stage::attack:
                level += p.attackIncrement;
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = Stage::decay;
                }
                break;

            case Stage::decay:
                level = p.sustain + (level - p.sustain) * p.decayCoef;
                if (std::abs (level - p.sustain) < 1.0e-4f)
                    stage = Stage::sustain;
                break;

            case Stage::sustain:
                level += (p.sustain - level) * p.sustainSmoothing;
                break;

            case Stage::release:
                level *= p.releaseCoef;
                if (level < 1.0e-4f)
                    reset();
                break;
        }

        return level;
    }

private:
    Stage stage = Stage::idle;
    float level = 0.0f;
};

} // namespace wavesketch
