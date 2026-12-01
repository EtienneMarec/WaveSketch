#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

#include "Sketch.h"
#include "Theme.h"

namespace wavesketch
{

// Virtual keyboard: hand-drawn in the paper theme, classic in the dark theme.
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

        // Separation between two keys: a vertical felt-pen line.
        g.setColour (p.ink.withAlpha (0.85f));
        sketch::stroke (g, sketch::line ({ area.getX(), area.getY() + 1.0f }, { area.getX(), area.getBottom() - 1.0f },
                                         static_cast<juce::uint32> (note) * 97u, 0.7f, 0.0f), 1.2f);

        if (const auto text = getWhiteNoteText (note); text.isNotEmpty())
        {
            g.setColour (p.ink.withAlpha (0.7f));
            g.setFont (theme::handFont (juce::jmin (12.5f, getKeyWidth() * 0.8f)));
            // Text squeezed if needed: some handwritten digits ("2", "7") are wide.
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

        // Black key "coloured in" with felt pen, with slightly irregular edges.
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
