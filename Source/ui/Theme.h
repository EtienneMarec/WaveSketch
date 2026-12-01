#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "UiResources.h"

// Look of the UI. Two themes:
//  - paper (main theme): "hand-drawn" diagram, black ink on paper, based on
//    the original sketch of the plugin;
//  - dark: the original dark, minimal UI.
// Everything is vector-drawn (no bitmap image except the paper grain), so the display
// stays sharp whatever the Windows display scaling (125 %, 150 %...).
namespace wavesketch::theme
{

enum class ThemeId
{
    paper,
    dark
};

struct Palette
{
    ThemeId id;
    bool handDrawn;          // shaky strokes + handwritten font
    juce::Colour background;  // window background
    juce::Colour panel;       // panel background
    juce::Colour panelRaised; // buttons, menus, tooltips
    juce::Colour outline;     // outlines (dark theme)
    juce::Colour ink;         // stroke ink (paper theme)
    juce::Colour text;
    juce::Colour textDim;
    juce::Colour accent;      // knobs, active elements
    juce::Colour highlight;   // pressed button (highlighter in the paper theme)
    juce::Colour curve;       // waveform curve
    juce::Colour points;      // control points
    juce::Colour grid, gridStrong, zeroLine;
    juce::Colour whiteKey, blackKey;
};

const Palette& getPalette (ThemeId);

// Palette of the LookAndFeel drawing this component (paper theme if it is not ours).
const Palette& paletteOf (juce::Component&);

// Handwritten font for titles, buttons and labels (drawn by hand, embedded in the plugin).
juce::Font handFont (float height);

// Clean font, for numeric values and tooltips (readable even when small).
juce::Font uiFont (float height, bool bold = false);

// Font for "title" texts depending on the theme (handwritten or clean).
juce::Font titleFont (const Palette&, float height, bool bold = false);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    explicit LookAndFeel (ThemeId = ThemeId::paper);

    void setTheme (ThemeId);
    const Palette& getPalette() const noexcept { return *palette; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool isMouseOverButton, bool isButtonDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    juce::Font getPopupMenuFont() override;

    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void drawCornerResizer (juce::Graphics&, int width, int height, bool isMouseOver, bool isMouseDragging) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

private:
    void applyColours();

    // Keeps the font and the texture alive as long as the UI exists (see UiResources.h).
    juce::SharedResourcePointer<UiResources> resources;
    const Palette* palette;
};

} // namespace wavesketch::theme
