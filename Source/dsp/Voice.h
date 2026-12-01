#pragma once

#include "Envelope.h"
#include "Wavetable.h"

#include <cstdint>

namespace wavesketch
{

// Everything a voice needs to render a chunk of signal.
struct VoiceRenderContext
{
    const WavetableSet* current = nullptr;
    const WavetableSet* previous = nullptr; // not null during a crossfade between two waveforms
    const float* crossfade = nullptr;       // weight of `current` (0 → 1) for each sample of the crossfade
    double sampleRate = 44100.0;
    float pitchBendSemitones = 0.0f;
    EnvelopeParams envelope;
};

// A voice = a note that is sounding: an oscillator (looping over the table)
// multiplied by its ADSR envelope and by the velocity.
class Voice
{
public:
    void prepare (double newSampleRate) noexcept;

    // Starts a note. If the voice was still sounding (voice stealing), it first fades
    // to silence over a few milliseconds to avoid a click.
    void start (int midiNote, float velocity, std::uint64_t order) noexcept;
    void release() noexcept;      // note off: moves to the release stage
    void stopQuickly() noexcept;  // cuts the voice with a very short fade (All Sound Off)

    // Adds the voice's signal into `out`.
    void render (float* out, int numSamples, const VoiceRenderContext& context) noexcept;

    bool isActive() const noexcept           { return envelope.isActive() || fading; }
    bool isReleasing() const noexcept        { return ! held && ! sustainedByPedal; }
    int getNote() const noexcept             { return note; }
    bool isHeld() const noexcept             { return held; }
    std::uint64_t getOrder() const noexcept  { return order; }
    float getLevel() const noexcept          { return envelope.getLevel() * (fading ? fadeGain : 1.0f); }

    // Sustain pedal: the note is released but keeps sounding while the pedal is held down.
    void setSustainedByPedal() noexcept      { held = false; sustainedByPedal = true; }
    bool isSustainedByPedal() const noexcept { return sustainedByPedal; }

private:
    void begin (int midiNote, float velocity) noexcept;
    void updatePitch (const VoiceRenderContext& context) noexcept;
    float readSet (const WavetableSet& set) const noexcept;

    Envelope envelope;
    double sampleRate = 44100.0;
    double phase = 0.0;
    double phaseIncrement = 0.0;

    // Table octave (mipmap) in use. When pitch bend moves to another octave,
    // we go from the old one to the new one with a very short crossfade.
    int level = -1;
    int previousLevel = -1;
    float levelFade = 1.0f;
    float levelFadeStep = 1.0f;

    int note = -1;          // "logical" note (the one a note off must release)
    int soundingNote = -1;  // note actually played (differs from `note` during voice stealing)
    float velocityGain = 0.0f;
    std::uint64_t order = 0;
    bool held = false;
    bool sustainedByPedal = false;

    bool fading = false;
    float fadeGain = 1.0f;
    float fadeStep = 0.0f;

    bool hasPendingNote = false;
    bool pendingReleased = false;
    float pendingVelocity = 0.0f;
};

} // namespace wavesketch
