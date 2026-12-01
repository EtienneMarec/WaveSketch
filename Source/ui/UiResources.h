#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace wavesketch
{

// Shared graphics resources: the handwritten font and the paper grain.
//
// To be used through juce::SharedResourcePointer<UiResources>: they are created when the
// first plugin window opens and released (on the message thread) when the last one closes.
// Never in "static" variables: those would be destroyed while the plugin DLL is being
// unloaded, a moment when releasing a Windows font (DirectWrite) can hang the host.
struct UiResources
{
    UiResources();

    // Hand-drawn font, split over two files (75 characters at most each):
    //  - the first one: letters, accents and basic punctuation;
    //  - the second one ("Myfont2"): digits and symbols. It is used automatically for
    //    characters missing from the first one, as long as this pointer keeps it loaded.
    juce::Typeface::Ptr handTypeface;       // nullptr if the file cannot be read
    juce::Typeface::Ptr handSymbolsTypeface;
    juce::Image paperTexture;               // small tile of paper grain

    static constexpr const char* handSymbolsFamily = "Myfont2";
};

} // namespace wavesketch
