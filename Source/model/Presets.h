#pragma once

#include "WaveformState.h"
#include "i18n/Strings.h"

namespace wavesketch
{

struct WaveformPreset
{
    const char* nameFrench;
    const char* nameEnglish;
    WaveformState state;

    juce::String getName (i18n::Language language) const
    {
        return juce::String::fromUTF8 (language == i18n::Language::french ? nameFrench : nameEnglish);
    }
};

// Waveforms intégrées, proposées dans le menu "Presets".
const std::vector<WaveformPreset>& getBuiltInPresets();

} // namespace wavesketch
