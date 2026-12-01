#pragma once

#include <juce_data_structures/juce_data_structures.h>

#include "dsp/Wavetable.h"

#include <optional>
#include <vector>

namespace wavesketch
{

enum class EditMode
{
    freehand, // free drawing, sample by sample
    points    // control points joined by a smooth curve
};

// A control point: x = position in the period [0, 1), y = value [-1, 1].
struct ControlPoint
{
    float x = 0.0f;
    float y = 0.0f;

    bool operator== (const ControlPoint& other) const noexcept { return x == other.x && y == other.y; }
};

// Everything that describes the edited waveform: this is what gets saved in the project
// and in files, and what undo (Ctrl+Z) restores.
struct WaveformState
{
    static constexpr int kMinPoints = 2;
    static constexpr int kMaxPoints = 64;
    static constexpr int kPointsWhenConverting = 16;

    EditMode mode = EditMode::freehand;
    WaveformData samples {};          // the curve shown and played (in points mode: computed from the points)
    std::vector<ControlPoint> points; // sorted by x

    bool operator== (const WaveformState& other) const noexcept
    {
        return mode == other.mode && samples == other.samples && points == other.points;
    }

    bool operator!= (const WaveformState& other) const noexcept { return ! operator== (other); }

    static WaveformState fromSamples (const WaveformData& samples);
    static WaveformState fromPoints (std::vector<ControlPoint> points);

    // Changes mode. To points mode: reuses the existing points if they still match
    // the drawing, otherwise creates new ones by sampling the current curve.
    WaveformState withMode (EditMode newMode) const;

    // Serialisation (Ableton project and .wavesketch files). Numbers are stored as binary
    // (base64) for an exact, bit-for-bit restore.
    juce::ValueTree toValueTree() const;
    static std::optional<WaveformState> fromValueTree (const juce::ValueTree&);

    static inline const juce::Identifier treeType { "WAVEFORM" };
};

// Smooth periodic curve through the points (monotone cubic Hermite, Fritsch-Carlson
// method): the curve never overshoots the points, so there are no spurious "bumps".
WaveformData renderPoints (const std::vector<ControlPoint>& points);

// Sorts, clamps and removes duplicates from a list of points.
std::vector<ControlPoint> sanitisePoints (std::vector<ControlPoint> points);

// Waveform files (.wavesketch, XML format). Errors are codes: the UI displays
// them in the chosen language.
inline constexpr const char* kWaveformFileExtension = ".wavesketch";

enum class FileError
{
    none,
    notXml,          // unreadable file or not XML
    invalidWaveform, // valid XML but not a WaveSketch waveform
    cannotWrite
};

FileError saveWaveformFile (const WaveformState&, const juce::File&);
std::optional<WaveformState> loadWaveformFile (const juce::File&, FileError& error);

} // namespace wavesketch
