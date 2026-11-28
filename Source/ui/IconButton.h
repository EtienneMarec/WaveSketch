#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "Theme.h"

namespace wavesketch
{

// Bouton rond avec une icône dessinée (comme le crayon entouré du croquis d'origine).
class IconButton final : public juce::Button
{
public:
    enum class Icon
    {
        pencil, // mode main levée
        points, // mode points
        moon,     // passer au thème sombre
        paper,    // passer au thème papier
        settings, // réglages audio / MIDI (version autonome)
        minimise, // réduire la fenêtre (version autonome)
        close     // fermer (version autonome)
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
