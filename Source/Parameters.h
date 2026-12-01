#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// IDs of the automatable parameters. They are saved in Ableton projects:
// never rename them once the plugin has been distributed.
namespace wavesketch::params
{
    inline constexpr const char* attack    = "attack";
    inline constexpr const char* decay     = "decay";
    inline constexpr const char* sustain   = "sustain";
    inline constexpr const char* release   = "release";
    inline constexpr const char* gain      = "gain";
    inline constexpr const char* bendRange = "bendRange";

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
}
