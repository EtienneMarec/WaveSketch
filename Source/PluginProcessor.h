#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>

#include "dsp/SynthEngine.h"
#include "dsp/TablePublisher.h"
#include "dsp/WavetableBuilder.h"
#include "model/WaveformState.h"

// The "processor" is the core of the plugin: it is what the host (Ableton) calls
// to produce the sound (processBlock) and to save/restore the state.
// The graphical interface (the editor) is a separate object, created and destroyed
// on demand when the user opens or closes the plugin window.
class WaveSketchProcessor final : public juce::AudioProcessor,
                                  public juce::ChangeBroadcaster, // tells the UI when the waveform changes
                                  private juce::MidiKeyboardState::Listener,
                                  private juce::Timer
{
public:
    WaveSketchProcessor();
    ~WaveSketchProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override                             { return 1; }
    int getCurrentProgram() override                          { return 0; }
    void setCurrentProgram (int) override                     {}
    const juce::String getProgramName (int) override          { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    // Saved in the project: parameters + waveform (mode, curve, points) + window size.
    // The host may call these two methods from any thread (except the audio thread).
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState& getParameters() noexcept { return parameters; }
    juce::MidiKeyboardState& getKeyboardState() noexcept         { return keyboardState; }
    juce::UndoManager& getUndoManager() noexcept                 { return undoManager; }

    // Edited waveform. Reads and writes are protected by a lock shared between the UI
    // and the host, never with the audio thread (which only sees the published tables).
    wavesketch::WaveformState getWaveformState() const;

    // Replaces the waveform without adding it to the history (used during a mouse gesture).
    void setWaveformState (const wavesketch::WaveformState& newState);

    // Replaces the waveform as one undoable step (Ctrl+Z).
    void applyWaveformChange (const wavesketch::WaveformState& newState, const juce::String& actionName);

    // Ends a gesture (stroke, point move...): the whole gesture becomes a single undoable step.
    void commitWaveformGesture (const wavesketch::WaveformState& stateBeforeGesture, const juce::String& actionName);

    // Window size, remembered in the project (0 = default size).
    juce::Point<int> getSavedEditorSize() const noexcept { return { editorWidth.load(), editorHeight.load() }; }
    void setSavedEditorSize (juce::Point<int> size) noexcept { editorWidth = size.x; editorHeight = size.y; }

private:
    void handleNoteOn (juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity) override;
    void handleNoteOff (juce::MidiKeyboardState*, int midiChannel, int midiNoteNumber, float velocity) override;
    void pushKeyboardEvent (std::uint8_t status, int note, float velocity);
    void timerCallback() override;

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float>* attackParam = nullptr;
    std::atomic<float>* decayParam = nullptr;
    std::atomic<float>* sustainParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* gainParam = nullptr;
    std::atomic<float>* bendRangeParam = nullptr;

    // Order matters: the engine and the builder thread use tablePublisher,
    // so they must be constructed after it and destroyed before it.
    wavesketch::TablePublisher tablePublisher;
    wavesketch::SynthEngine engine { tablePublisher };
    wavesketch::WavetableBuilder tableBuilder { tablePublisher };
    juce::SmoothedValue<float> masterGain;

    mutable juce::CriticalSection waveformLock;
    wavesketch::WaveformState waveformState;

    juce::UndoManager undoManager { 200, 30 }; // at least 30 steps, at most 200
    std::atomic<bool> undoHistoryNeedsClearing { false };

    std::atomic<int> editorWidth { 0 }, editorHeight { 0 };

    // UI virtual keyboard: notes reach the audio thread through a lock-free queue.
    struct KeyboardEvent { std::uint8_t bytes[3]; };
    juce::MidiKeyboardState keyboardState;
    juce::AbstractFifo keyboardFifo { 256 };
    std::array<KeyboardEvent, 256> keyboardEvents {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveSketchProcessor)
};
