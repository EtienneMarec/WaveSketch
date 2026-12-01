#pragma once

#include "Wavetable.h"

// Transformations applied to the waveform drawing (UI side, never on the audio thread).
namespace wavesketch::ops
{

// Draws a segment between two positions (fractional index into the table, value in [-1, 1])
// filling EVERY sample in between: even if the mouse jumps several pixels
// between two events, the drawing is left without any gap.
void drawLine (WaveformData& data, float index0, float value0, float index1, float value1) noexcept;

// Circular smoothing (moving average applied twice, the end of the period wrapping to the start).
void smooth (WaveformData& data, int radius = 8) noexcept;

// Phase (polarity) inversion: the waveform is flipped upside down.
void invert (WaveformData& data) noexcept;

} // namespace wavesketch::ops
