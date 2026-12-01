#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// "Hand-drawn" strokes: slightly shaky lines that overshoot a little at the corners,
// circles that don't quite close... like a felt-pen diagram.
//
// The wobble is computed from a "seed": the same seed always gives exactly the same
// stroke. So the UI does not "move" on every repaint, and each element keeps its own
// small imperfection. Everything stays vector-based: sharp at every size and Windows
// display scaling.
namespace wavesketch::sketch
{

// Stable seed from a name (e.g. "sine-button").
juce::uint32 seedFrom (const juce::String& id) noexcept;

// wobble = amplitude of the wobble in pixels; overshoot = maximum overshoot at the ends.
juce::Path line (juce::Point<float> a, juce::Point<float> b, juce::uint32 seed,
                 float wobble = 1.1f, float overshoot = 3.0f);

juce::Path rectangle (juce::Rectangle<float> area, juce::uint32 seed, float wobble = 1.1f, float overshoot = 3.0f);

// Ellipse drawn in a single gesture, overlapping slightly at the end.
juce::Path ellipse (juce::Rectangle<float> area, juce::uint32 seed, float wobble = 0.025f);

// Arc of a circle (angles in radians, 0 = twelve o'clock, clockwise as in JUCE).
juce::Path arc (juce::Point<float> centre, float radius, float startAngle, float endAngle,
                juce::uint32 seed, float wobble = 0.8f);

// Felt-pen stroke: rounded ends.
void stroke (juce::Graphics&, const juce::Path&, float thickness);

// Fills an area with diagonal hatching (for "coloured-in" elements).
void hatch (juce::Graphics&, const juce::Path& shape, juce::uint32 seed, float spacing, float thickness);

// Small paper grain texture, to be tiled over the background.
juce::Image paperTexture();

} // namespace wavesketch::sketch
