#pragma once

#include "TablePublisher.h"
#include "Voice.h"

#include <array>
#include <cstdint>

namespace wavesketch
{

// The synth engine, used entirely from the audio thread: it receives MIDI,
// spreads the notes over 16 voices and mixes their signal.
// No method allocates memory, takes a lock or touches the UI.
class SynthEngine
{
public:
    static constexpr int kNumVoices = 16;
    static constexpr int kMaxChunk = 256;       // internal rendering is done in chunks of at most 256 samples
    static constexpr double kCrossfadeSeconds = 0.02; // crossfade when the waveform changes

    explicit SynthEngine (TablePublisher& publisher);
    ~SynthEngine();

    void prepare (double sampleRate);

    // Settings, to be called at the start of every block.
    void setEnvelope (float attackSec, float decaySec, float sustain, float releaseSec) noexcept;
    void setPitchBendRange (float semitones) noexcept { pitchBendRange = semitones; }

    // Raw MIDI message (bytes), without juce::MidiMessage which may allocate for SysEx.
    void handleMidi (const std::uint8_t* data, int numBytes) noexcept;

    void noteOn (int note, float velocity) noexcept;
    void noteOff (int note) noexcept;
    void setSustainPedal (bool isDown) noexcept;
    void setPitchWheel (float normalised) noexcept { pitchWheel = normalised; } // -1..+1
    void allNotesOff() noexcept;
    void allSoundOff() noexcept;

    // Writes (replaces) `numSamples` mono samples into `out`.
    void render (float* out, int numSamples) noexcept;

    int getNumActiveVoices() const noexcept;
    bool isCrossfading() const noexcept { return previous != nullptr; }

private:
    void acquireNewTables() noexcept;
    Voice* findVoiceToStart() noexcept;

    TablePublisher& publisher;
    std::array<Voice, kNumVoices> voices;

    WavetableSet* current = nullptr;
    WavetableSet* previous = nullptr;
    WavetableSet* waitingToRetire = nullptr; // when the return queue was full
    float crossfadePosition = 1.0f;
    float crossfadeStep = 1.0f;

    double sampleRate = 44100.0;
    float attack = 0.005f, decay = 0.3f, sustain = 0.8f, release = 0.3f;
    EnvelopeParams envelopeParams;
    float pitchBendRange = 2.0f;
    float pitchWheel = 0.0f;
    bool sustainPedalDown = false;
    std::uint64_t noteCounter = 0;
};

} // namespace wavesketch
