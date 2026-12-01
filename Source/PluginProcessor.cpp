#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "dsp/WaveShapes.h"

using namespace wavesketch;

namespace
{
    const juce::Identifier stateType { "WaveSketchState" };

    // One step of the history: the state of the waveform before and after the change.
    class WaveformChangeAction final : public juce::UndoableAction
    {
    public:
        WaveformChangeAction (WaveSketchProcessor& p, WaveformState beforeState, WaveformState afterState)
            : processor (p), before (std::move (beforeState)), after (std::move (afterState)) {}

        bool perform() override { processor.setWaveformState (after); return true; }
        bool undo() override    { processor.setWaveformState (before); return true; }
        int getSizeInUnits() override { return 1; }

    private:
        WaveSketchProcessor& processor;
        WaveformState before, after;
    };
}

WaveSketchProcessor::WaveSketchProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", params::createLayout())
{
    attackParam    = parameters.getRawParameterValue (params::attack);
    decayParam     = parameters.getRawParameterValue (params::decay);
    sustainParam   = parameters.getRawParameterValue (params::sustain);
    releaseParam   = parameters.getRawParameterValue (params::release);
    gainParam      = parameters.getRawParameterValue (params::gain);
    bendRangeParam = parameters.getRawParameterValue (params::bendRange);

    // First table built straight away, so the sound is ready from the very first block.
    waveformState = WaveformState::fromSamples (makeBasicShape (BasicShape::sine));
    tablePublisher.publish (WavetableSet::create (waveformState.samples));

    keyboardState.addListener (this);
    startTimerHz (10); // garbage collection of old tables
}

WaveSketchProcessor::~WaveSketchProcessor()
{
    stopTimer();
    keyboardState.removeListener (this);
}

void WaveSketchProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);

    masterGain.reset (sampleRate, 0.05); // 50 ms to follow a change of volume
    masterGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));
}

void WaveSketchProcessor::releaseResources()
{
}

bool WaveSketchProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    // A synth has no audio input; mono or stereo output is accepted.
    if (layouts.getMainInputChannelSet() != juce::AudioChannelSet::disabled())
        return false;

    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void WaveSketchProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (buffer.getNumChannels() == 0 || numSamples == 0)
        return;

    engine.setEnvelope (attackParam->load(), decayParam->load(), sustainParam->load(), releaseParam->load());
    engine.setPitchBendRange (bendRangeParam->load());
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (gainParam->load()));

    // Notes played with the mouse on the virtual keyboard
    {
        const auto scope = keyboardFifo.read (keyboardFifo.getNumReady());
        scope.forEach ([this] (int index)
        {
            engine.handleMidi (keyboardEvents[static_cast<size_t> (index)].bytes, 3);
        });
    }

    // The block is split at the positions of the MIDI events: each note starts
    // exactly on the sample requested by the host, whatever the buffer size.
    float* mono = buffer.getWritePointer (0);
    int position = 0;

    for (const auto metadata : midi)
    {
        const int eventPosition = juce::jlimit (0, numSamples, metadata.samplePosition);

        if (eventPosition > position)
        {
            engine.render (mono + position, eventPosition - position);
            position = eventPosition;
        }

        engine.handleMidi (metadata.data, metadata.numBytes);
    }

    if (position < numSamples)
        engine.render (mono + position, numSamples - position);

    masterGain.applyGain (mono, numSamples);

    for (int channel = 1; channel < buffer.getNumChannels(); ++channel)
        buffer.copyFrom (channel, 0, mono, numSamples);
}

juce::AudioProcessorEditor* WaveSketchProcessor::createEditor()
{
    return new WaveSketchEditor (*this);
}

//==============================================================================
WaveformState WaveSketchProcessor::getWaveformState() const
{
    const juce::ScopedLock lock (waveformLock);
    return waveformState;
}

void WaveSketchProcessor::setWaveformState (const WaveformState& newState)
{
    {
        const juce::ScopedLock lock (waveformLock);
        if (newState == waveformState)
            return;

        waveformState = newState;
    }

    tableBuilder.requestBuild (newState.samples); // computed in the background, then published to the audio thread
    sendChangeMessage();
}

void WaveSketchProcessor::applyWaveformChange (const WaveformState& newState, const juce::String& actionName)
{
    const auto before = getWaveformState();
    if (before == newState)
        return;

    undoManager.beginNewTransaction (actionName);
    undoManager.perform (new WaveformChangeAction (*this, before, newState));
}

void WaveSketchProcessor::commitWaveformGesture (const WaveformState& stateBeforeGesture, const juce::String& actionName)
{
    const auto after = getWaveformState();
    if (after == stateBeforeGesture)
        return;

    undoManager.beginNewTransaction (actionName);
    undoManager.perform (new WaveformChangeAction (*this, stateBeforeGesture, after));
}

void WaveSketchProcessor::timerCallback()
{
    tablePublisher.collectGarbage();

    if (undoHistoryNeedsClearing.exchange (false))
        undoManager.clearUndoHistory();
}

//==============================================================================
void WaveSketchProcessor::handleNoteOn (juce::MidiKeyboardState*, int, int note, float velocity)
{
    pushKeyboardEvent (0x90, note, velocity);
}

void WaveSketchProcessor::handleNoteOff (juce::MidiKeyboardState*, int, int note, float)
{
    pushKeyboardEvent (0x80, note, 0.0f);
}

void WaveSketchProcessor::pushKeyboardEvent (std::uint8_t status, int note, float velocity)
{
    const KeyboardEvent event { { status,
                                  static_cast<std::uint8_t> (juce::jlimit (0, 127, note)),
                                  static_cast<std::uint8_t> (juce::jlimit (status == 0x90 ? 1 : 0, 127, juce::roundToInt (velocity * 127.0f))) } };

    const auto scope = keyboardFifo.write (1);
    scope.forEach ([this, &event] (int index) { keyboardEvents[static_cast<size_t> (index)] = event; });
}

//==============================================================================
void WaveSketchProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree root (stateType);
    root.setProperty ("version", 1, nullptr);
    root.setProperty ("pluginVersion", JucePlugin_VersionString, nullptr);
    root.setProperty ("editorWidth", editorWidth.load(), nullptr);
    root.setProperty ("editorHeight", editorHeight.load(), nullptr);
    root.appendChild (parameters.copyState(), nullptr);
    root.appendChild (getWaveformState().toValueTree(), nullptr);

    if (auto xml = root.createXml())
        copyXmlToBinary (*xml, destData);
}

void WaveSketchProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr)
        return; // unreadable data: keep the current state

    const auto root = juce::ValueTree::fromXml (*xml);

    if (root.hasType (parameters.state.getType()))
    {
        // Old format (steps 2 to 4): parameters only.
        parameters.replaceState (root);
        return;
    }

    if (! root.hasType (stateType))
        return;

    if (const auto paramsTree = root.getChildWithName (parameters.state.getType()); paramsTree.isValid())
        parameters.replaceState (paramsTree.createCopy());

    if (const auto restored = WaveformState::fromValueTree (root.getChildWithName (WaveformState::treeType)))
        setWaveformState (*restored);

    editorWidth = static_cast<int> (root.getProperty ("editorWidth", 0));
    editorHeight = static_cast<int> (root.getProperty ("editorHeight", 0));

    // The undo history no longer applies to this new state. The UndoManager can only be used
    // from the message thread: if the host calls us from another thread, the timer takes care of it.
    if (juce::MessageManager::existsAndIsCurrentThread())
        undoManager.clearUndoHistory();
    else
        undoHistoryNeedsClearing = true;
}

// Entry point called by the JUCE wrapper (VST3 or Standalone).
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new WaveSketchProcessor();
}
