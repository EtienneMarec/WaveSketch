#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Sketch.h"
#include "Theme.h"

namespace wavesketch
{

// Clavier virtuel : dessiné à la main en thème papier, classique en thème sombre.
class SketchKeyboard final : public juce::MidiKeyboardComponent
{
public:
    using juce::MidiKeyboardComponent::MidiKeyboardComponent;

protected:
    void drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour lineColour, juce::Colour textColour) override
    {
        const auto& p = theme::paletteOf (*this);
        if (! p.handDrawn)
        {
            juce::MidiKeyboardComponent::drawWhiteNote (note, g, area, isDown, isOver, lineColour, textColour);
            return;
        }

        if (isDown || isOver)
        {
            g.setColour (isDown ? p.accent.withAlpha (0.35f) : p.highlight.withAlpha (0.45f));
            g.fillRect (area.reduced (1.5f, 1.0f));
        }

        // Séparation entre deux touches : un trait vertical au feutre.
        g.setColour (p.ink.withAlpha (0.85f));
        sketch::stroke (g, sketch::line ({ area.getX(), area.getY() + 1.0f }, { area.getX(), area.getBottom() - 1.0f },
                                         static_cast<juce::uint32> (note) * 97u, 0.7f, 0.0f), 1.2f);

        if (const auto text = getWhiteNoteText (note); text.isNotEmpty())
        {
            g.setColour (p.ink.withAlpha (0.7f));
            g.setFont (theme::handFont (juce::jmin (11.0f, getKeyWidth() * 0.7f)));
            // Texte resserré si besoin : certains chiffres manuscrits (« 2 », « 7 ») sont larges.
            g.drawFittedText (text, area.withTrimmedBottom (2.0f).toNearestInt(), juce::Justification::centredBottom, 1, 0.4f);
        }
    }

    void drawBlackNote (int note, juce::Graphics& g, juce::Rectangle<float> area,
                        bool isDown, bool isOver, juce::Colour noteFillColour) override
    {
        const auto& p = theme::paletteOf (*this);
        if (! p.handDrawn)
        {
            juce::MidiKeyboardComponent::drawBlackNote (note, g, area, isDown, isOver, noteFillColour);
            return;
        }

        // Touche noire « coloriée » au feutre, aux bords un peu irréguliers.
        juce::Random random (note * 131 + 7);
        const auto j = [&random] { return (random.nextFloat() - 0.5f) * 1.6f; };
        const auto r = area.reduced (1.0f, 0.0f).withTrimmedBottom (1.0f);

        juce::Path key;
        key.addQuadrilateral (r.getX() + j(), r.getY(), r.getRight() + j(), r.getY(),
                              r.getRight() + j(), r.getBottom() + j(), r.getX() + j(), r.getBottom() + j());

        g.setColour (isDown ? p.accent : (isOver ? p.ink.withAlpha (0.75f) : p.ink.withAlpha (0.92f)));
        g.fillPath (key);
    }
};

} // namespace wavesketch
