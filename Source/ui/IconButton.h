#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"

namespace wavesketch
{

// Round button with a drawn icon (like the circled pencil of the original sketch).
class IconButton final : public juce::Button
{
public:
    enum class Icon
    {
        pencil, // freehand mode
        points, // points mode
        moon,     // switch to the dark theme
        paper,    // switch to the paper theme
        settings, // audio / MIDI settings (standalone app)
        minimise, // minimise the window (standalone app)
        close     // close (standalone app)
    };

    explicit IconButton (const juce::String& name) : juce::Button (name) {}

    void setIcon (Icon newIcon)
    {
        icon = newIcon;
        repaint();
    }

    void paintButton (juce::Graphics&, bool isMouseOver, bool isButtonDown) override;

private:
    Icon icon = Icon::pencil;
};

} // namespace wavesketch
