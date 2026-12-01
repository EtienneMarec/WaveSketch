#pragma once

#include "PluginProcessor.h"
#include "ui/Theme.h"
#include "ui/UiSettings.h"

// Large drawing area: shows one period of the waveform and lets you edit it with the mouse.
//  - Freehand mode: you draw the curve directly.
//  - Points mode: click = add a point (and move it), drag = move,
//    right-click or double-click on a point = delete it.
// Every movement sends the new waveform to the processor (computed in the background, then
// crossfaded on the audio side, so no click). A complete gesture (from press to release) = one undo step.
class WaveformEditor final : public juce::Component,
                             private juce::ChangeListener
{
public:
    explicit WaveformEditor (WaveSketchProcessor&);
    ~WaveformEditor() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;

    juce::Rectangle<float> getPlotArea() const;
    float xToIndex (float x) const;
    float xToPhase (float x) const;
    float yToValue (float y) const;
    juce::Point<float> pointToScreen (const wavesketch::ControlPoint&) const;
    int findPointAt (juce::Point<float> position) const;

    void beginGesture();
    void pushLiveState();
    void freehandDrawTo (juce::Point<float> position);
    void movePoint (int index, juce::Point<float> position);
    void deletePoint (int index);

    void paintGrid (juce::Graphics&, juce::Rectangle<float> area, const wavesketch::theme::Palette&) const;
    void paintCurve (juce::Graphics&, juce::Rectangle<float> area, const wavesketch::theme::Palette&) const;
    void paintPoints (juce::Graphics&, const wavesketch::theme::Palette&) const;

    WaveSketchProcessor& audioProcessor;
    juce::SharedResourcePointer<wavesketch::UiSettings> language;
    wavesketch::WaveformState state; // displayed copy (authoritative during a gesture)

    bool gestureActive = false;
    wavesketch::WaveformState stateBeforeGesture;
    juce::String gestureName;

    float lastIndex = 0.0f;
    float lastValue = 0.0f;
    int draggedPoint = -1;
    int hoveredPoint = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformEditor)
};
