#include "Theme.h"
#include "Sketch.h"
#include "UiResources.h"

#include <juce_audio_utils/juce_audio_utils.h>

namespace wavesketch::theme
{

namespace
{
    const Palette paperPalette {
        ThemeId::paper, true,
        juce::Colour (0xfff4f0e6), // papier
        juce::Colour (0x00000000), // panneaux : le papier transparaît
        juce::Colour (0xfff9f6ef),
        juce::Colour (0xff1c1c1e),
        juce::Colour (0xff1c1c1e), // encre noire
        juce::Colour (0xff1c1c1e),
        juce::Colour (0xff6f6a60), // crayon gris
        juce::Colour (0xff2747a0), // stylo bleu
        juce::Colour (0xffffd84a), // surligneur jaune
        juce::Colour (0xff2747a0),
        juce::Colour (0xffc63a2f), // stylo rouge
        juce::Colour (0xffdcd5c5), juce::Colour (0xffc9c1ae), juce::Colour (0xff1c1c1e),
        juce::Colour (0xfffbf9f3), juce::Colour (0xff1c1c1e)
    };

    const Palette darkPalette {
        ThemeId::dark, false,
        juce::Colour (0xff121418),
        juce::Colour (0xff1b1e25),
        juce::Colour (0xff232731),
        juce::Colour (0xff2c313c),
        juce::Colour (0xff2c313c),
        juce::Colour (0xffe6e8ee),
        juce::Colour (0xff8a90a0),
        juce::Colour (0xff4fc3f7),
        juce::Colour (0xff4fc3f7),
        juce::Colour (0xff4fc3f7),
        juce::Colour (0xffffb74d),
        juce::Colour (0xff252932), juce::Colour (0xff30353f), juce::Colour (0xff5a6070),
        juce::Colour (0xffd9dce3), juce::Colour (0xff1f2229)
    };
}

namespace
{
    constexpr float kTooltipFontSize = 14.5f;
    constexpr float kTooltipPaddingX = 8.0f, kTooltipPaddingY = 5.0f;

    // Texte d'info-bulle sur plusieurs lignes équilibrées, 380 pixels de large au maximum.
    juce::TextLayout layoutTooltip (const juce::String& text, juce::Colour colour)
    {
        juce::AttributedString s;
        s.setJustification (juce::Justification::centredLeft);
        s.append (text, uiFont (kTooltipFontSize), colour);

        juce::TextLayout layout;
        layout.createLayoutWithBalancedLineLengths (s, 380.0f);
        return layout;
    }
}

const Palette& getPalette (ThemeId id)
{
    return id == ThemeId::dark ? darkPalette : paperPalette;
}

const Palette& paletteOf (juce::Component& component)
{
    if (auto* lf = dynamic_cast<LookAndFeel*> (&component.getLookAndFeel()))
        return lf->getPalette();

    return paperPalette;
}

juce::Font handFont (float height)
{
    // Police dessinée à la main, intégrée au plugin (Resources/fonts), en deux fichiers : les lettres
    // viennent de la première, les chiffres et symboles de la seconde. Segoe Print (manuscrite elle
    // aussi) ne sert qu'en dernier recours, pour un caractère absent des deux.
    const juce::SharedResourcePointer<UiResources> resources;

    if (resources->handTypeface == nullptr)
        return juce::Font (juce::FontOptions ("Segoe Print", height * 0.82f, juce::Font::plain));

    // Ses lettres sont petites par rapport à sa hauteur nominale : on l'agrandit de 60 %.
    return juce::Font (juce::FontOptions (resources->handTypeface)
                           .withHeight (height * 1.6f)
                           .withFallbacks ({ UiResources::handSymbolsFamily, "Segoe Print" })
                           .withFallbackEnabled (true));
}

juce::Font uiFont (float height, bool bold)
{
    return juce::Font (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font titleFont (const Palette& p, float height, bool bold)
{
    return p.handDrawn ? handFont (height) : uiFont (height, bold);
}

//==============================================================================
LookAndFeel::LookAndFeel (ThemeId id)
    : palette (&theme::getPalette (id))
{
    applyColours();
}

void LookAndFeel::setTheme (ThemeId id)
{
    palette = &theme::getPalette (id);
    applyColours();
}

void LookAndFeel::applyColours()
{
    const auto& p = *palette;
    setColourScheme ({ p.background, p.panelRaised, p.panelRaised, p.outline, p.text, p.accent,
                       p.text, p.panelRaised, p.text });

    setColour (juce::ResizableWindow::backgroundColourId, p.background);

    setColour (juce::TextButton::buttonColourId, p.panelRaised);
    setColour (juce::TextButton::buttonOnColourId, p.highlight.withAlpha (0.22f));
    setColour (juce::TextButton::textColourOffId, p.text);
    setColour (juce::TextButton::textColourOnId, p.handDrawn ? p.text : p.accent);

    setColour (juce::Slider::rotarySliderFillColourId, p.accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, p.outline);
    setColour (juce::Slider::thumbColourId, p.text);
    setColour (juce::Slider::textBoxTextColourId, p.handDrawn ? p.ink.withAlpha (0.75f) : p.textDim);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, p.accent.withAlpha (0.35f));

    setColour (juce::Label::textColourId, p.text);
    setColour (juce::TextEditor::backgroundColourId, p.panelRaised);
    setColour (juce::TextEditor::textColourId, p.text);
    setColour (juce::TextEditor::outlineColourId, p.outline);
    setColour (juce::TextEditor::focusedOutlineColourId, p.accent);
    setColour (juce::CaretComponent::caretColourId, p.text);

    setColour (juce::ComboBox::backgroundColourId, p.panelRaised);
    setColour (juce::ComboBox::outlineColourId, p.outline);
    setColour (juce::ComboBox::textColourId, p.text);
    setColour (juce::ComboBox::arrowColourId, p.textDim);
    setColour (juce::PopupMenu::backgroundColourId, p.panelRaised);
    setColour (juce::PopupMenu::textColourId, p.text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, p.handDrawn ? p.highlight.withAlpha (0.6f) : p.accent.withAlpha (0.25f));
    setColour (juce::PopupMenu::highlightedTextColourId, p.text);

    setColour (juce::TooltipWindow::backgroundColourId, p.panelRaised);
    setColour (juce::TooltipWindow::textColourId, p.text);
    setColour (juce::TooltipWindow::outlineColourId, p.outline);

    setColour (juce::MidiKeyboardComponent::whiteNoteColourId, p.whiteKey);
    setColour (juce::MidiKeyboardComponent::blackNoteColourId, p.blackKey);
    setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, p.handDrawn ? p.ink : juce::Colour (0xff8a90a0));
    setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, (p.handDrawn ? p.highlight : p.accent).withAlpha (0.3f));
    setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, (p.handDrawn ? p.accent : p.accent).withAlpha (0.6f));
    setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, p.panelRaised);
    setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, p.textDim);
}

//==============================================================================
void LookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                    float startAngle, float endAngle, juce::Slider& slider)
{
    const auto& p = *palette;
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const float angle = startAngle + sliderPos * (endAngle - startAngle);
    const bool hover = slider.isMouseOverOrDragging() && slider.isEnabled();

    if (p.handDrawn)
    {
        // Croquis : un cercle au feutre, un arc au stylo bleu pour la valeur, une aiguille.
        const auto seed = sketch::seedFrom (slider.getName() + "knob" + juce::String (width));
        const float knobRadius = radius * 0.7f;
        const float arcRadius = radius * 0.92f;
        const float thickness = juce::jlimit (1.6f, 2.6f, radius * 0.06f);

        g.setColour (p.ink.withAlpha (0.25f));
        for (float a : { startAngle, endAngle })
            sketch::stroke (g, sketch::line (centre.getPointOnCircumference (arcRadius - 4.0f, a),
                                             centre.getPointOnCircumference (arcRadius + 4.0f, a), seed + 11, 0.4f, 0.0f),
                            thickness * 0.8f);

        g.setColour (p.accent);
        sketch::stroke (g, sketch::arc (centre, arcRadius, startAngle, angle, seed + 7), thickness * (hover ? 2.0f : 1.6f));

        g.setColour (p.ink);
        sketch::stroke (g, sketch::ellipse (juce::Rectangle<float> (knobRadius * 2.0f, knobRadius * 2.0f).withCentre (centre), seed),
                        thickness);
        sketch::stroke (g, sketch::line (centre.getPointOnCircumference (knobRadius * 0.15f, angle),
                                         centre.getPointOnCircumference (knobRadius * 0.85f, angle), seed + 3, 0.5f, 0.0f),
                        thickness * 1.3f);
        return;
    }

    const float trackWidth = juce::jmax (3.0f, radius * 0.14f);
    const float arcRadius = radius - trackWidth * 0.5f;

    // Piste de fond puis arc de valeur
    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
    g.setColour (p.outline);
    g.strokePath (track, juce::PathStrokeType (trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
    g.setColour (hover ? p.accent.brighter (0.2f) : p.accent);
    g.strokePath (value, juce::PathStrokeType (trackWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Bouton central et repère
    const float knobRadius = arcRadius - trackWidth * 1.4f;
    g.setColour (hover ? p.panelRaised.brighter (0.08f) : p.panelRaised);
    g.fillEllipse (juce::Rectangle<float> (knobRadius * 2.0f, knobRadius * 2.0f).withCentre (centre));

    const auto tip = centre.getPointOnCircumference (knobRadius * 0.8f, angle);
    const auto inner = centre.getPointOnCircumference (knobRadius * 0.25f, angle);
    g.setColour (p.text);
    g.drawLine ({ inner, tip }, juce::jmax (2.0f, trackWidth * 0.7f));
}

void LookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                        bool isMouseOverButton, bool isButtonDown)
{
    const auto& p = *palette;
    const bool on = button.getToggleState();

    if (p.handDrawn)
    {
        const auto bounds = button.getLocalBounds().toFloat().reduced (3.0f, 3.5f);
        const auto seed = sketch::seedFrom (button.getName() + button.getButtonText());

        if (on)
        {
            // Coup de surligneur, un peu de travers comme à la main.
            juce::Path marker;
            marker.addQuadrilateral (bounds.getX() + 2.0f, bounds.getY() + 3.0f,
                                     bounds.getRight() - 1.0f, bounds.getY() + 1.5f,
                                     bounds.getRight() - 2.0f, bounds.getBottom() - 2.0f,
                                     bounds.getX() + 1.0f, bounds.getBottom() - 1.0f);
            g.setColour (p.highlight.withAlpha (0.75f));
            g.fillPath (marker);
        }
        else if (isButtonDown || isMouseOverButton)
        {
            g.setColour (p.ink.withAlpha (isButtonDown ? 0.10f : 0.05f));
            g.fillRect (bounds.reduced (1.0f));
        }

        g.setColour (p.ink.withAlpha (button.isEnabled() ? 1.0f : 0.3f));
        sketch::stroke (g, sketch::rectangle (bounds, seed, 1.0f, 2.5f), on ? 2.0f : 1.6f);
        return;
    }

    const auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const float corner = juce::jmin (6.0f, bounds.getHeight() * 0.3f);

    auto fill = on ? p.accent.withAlpha (0.18f) : p.panelRaised;
    if (isButtonDown)           fill = fill.brighter (0.12f);
    else if (isMouseOverButton) fill = fill.brighter (0.06f);
    if (! button.isEnabled())   fill = fill.withMultipliedAlpha (0.5f);

    g.setColour (fill);
    g.fillRoundedRectangle (bounds, corner);
    g.setColour (on ? p.accent.withAlpha (0.7f) : p.outline);
    g.drawRoundedRectangle (bounds, corner, 1.0f);
}

void LookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool isMouseOverButton, bool isButtonDown)
{
    if (! palette->handDrawn)
    {
        juce::LookAndFeel_V4::drawButtonText (g, button, isMouseOverButton, isButtonDown);
        return;
    }

    g.setFont (getTextButtonFont (button, button.getHeight()));
    g.setColour (palette->ink.withAlpha (button.isEnabled() ? 1.0f : 0.3f));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (6, 2), juce::Justification::centred, 1, 0.7f);
}

juce::Font LookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    if (palette->handDrawn)
        return handFont (juce::jmin (19.0f, static_cast<float> (buttonHeight) * 0.52f));

    return uiFont (juce::jmin (16.5f, static_cast<float> (buttonHeight) * 0.52f));
}

void LookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool,
                                int, int, int, int, juce::ComboBox& box)
{
    const auto& p = *palette;

    if (p.handDrawn)
    {
        const auto bounds = juce::Rectangle<int> (width, height).toFloat().reduced (3.0f, 3.5f);
        const auto seed = sketch::seedFrom ("combo" + box.getName());

        if (box.isMouseOver (true))
        {
            g.setColour (p.ink.withAlpha (0.05f));
            g.fillRect (bounds.reduced (1.0f));
        }

        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (bounds, seed, 1.0f, 2.5f), 1.6f);

        // Petit « v » tracé au feutre
        const float s = juce::jmin (7.0f, bounds.getHeight() * 0.22f);
        const juce::Point<float> c (bounds.getRight() - s - 8.0f, bounds.getCentreY() + 1.0f);
        sketch::stroke (g, sketch::line (c.translated (-s, -s * 0.5f), c.translated (0.0f, s * 0.5f), seed + 9, 0.4f, 0.5f), 1.8f);
        sketch::stroke (g, sketch::line (c.translated (0.0f, s * 0.5f), c.translated (s, -s * 0.5f), seed + 10, 0.4f, 0.5f), 1.8f);
        return;
    }

    const auto bounds = juce::Rectangle<int> (width, height).toFloat().reduced (0.5f);
    const float corner = juce::jmin (6.0f, bounds.getHeight() * 0.3f);

    g.setColour (box.isMouseOver (true) ? p.panelRaised.brighter (0.06f) : p.panelRaised);
    g.fillRoundedRectangle (bounds, corner);
    g.setColour (box.hasKeyboardFocus (true) ? p.accent.withAlpha (0.7f) : p.outline);
    g.drawRoundedRectangle (bounds, corner, 1.0f);

    const float arrowSize = juce::jmin (10.0f, bounds.getHeight() * 0.3f);
    const auto arrowCentre = juce::Point<float> (bounds.getRight() - arrowSize - 6.0f, bounds.getCentreY());
    juce::Path arrow;
    arrow.addTriangle (arrowCentre.translated (-arrowSize * 0.5f, -arrowSize * 0.25f),
                       arrowCentre.translated (arrowSize * 0.5f, -arrowSize * 0.25f),
                       arrowCentre.translated (0.0f, arrowSize * 0.3f));
    g.setColour (p.textDim);
    g.fillPath (arrow);
}

juce::Font LookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    if (palette->handDrawn)
        return handFont (juce::jmin (19.0f, static_cast<float> (box.getHeight()) * 0.52f));

    return uiFont (juce::jmin (16.5f, static_cast<float> (box.getHeight()) * 0.52f));
}

void LookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    const auto& p = *palette;
    g.fillAll (p.panelRaised);

    if (p.handDrawn)
    {
        g.setTiledImageFill (sketch::paperTexture(), 0, 0, 1.0f);
        g.fillAll();
        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (juce::Rectangle<int> (width, height).toFloat().reduced (2.0f),
                                              sketch::seedFrom ("popup"), 0.8f, 0.0f), 1.6f);
    }
    else
    {
        g.setColour (p.outline);
        g.drawRect (0, 0, width, height);
    }
}

juce::Font LookAndFeel::getPopupMenuFont()
{
    return palette->handDrawn ? handFont (18.0f) : uiFont (16.0f);
}

void LookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int width, int height)
{
    const auto& p = *palette;
    const auto bounds = juce::Rectangle<int> (width, height).toFloat();

    g.setColour (p.panelRaised);
    g.fillRect (bounds);

    if (p.handDrawn)
    {
        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (bounds.reduced (1.5f), sketch::seedFrom (text), 0.6f, 0.0f), 1.3f);
    }
    else
    {
        g.setColour (p.outline);
        g.drawRect (bounds, 1.0f);
    }

    layoutTooltip (text, p.text).draw (g, bounds.reduced (kTooltipPaddingX, kTooltipPaddingY));
}

juce::Rectangle<int> LookAndFeel::getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                                    juce::Rectangle<int> parentArea)
{
    // Même mise en page que pour le dessin : la boîte a toujours la taille du texte agrandi.
    const auto layout = layoutTooltip (tipText, palette->text);
    const int w = juce::roundToInt (layout.getWidth() + 2.0f * kTooltipPaddingX) + 2;
    const int h = juce::roundToInt (layout.getHeight() + 2.0f * kTooltipPaddingY) + 2;

    return juce::Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                                 screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6,
                                 w, h)
        .constrainedWithin (parentArea);
}

void LookAndFeel::drawCornerResizer (juce::Graphics& g, int width, int height, bool isMouseOver, bool isMouseDragging)
{
    if (! palette->handDrawn)
    {
        juce::LookAndFeel_V4::drawCornerResizer (g, width, height, isMouseOver, isMouseDragging);
        return;
    }

    // Trois petits traits en diagonale, au feutre.
    const float w = static_cast<float> (width), h = static_cast<float> (height);
    g.setColour (palette->ink.withAlpha (isMouseOver || isMouseDragging ? 1.0f : 0.6f));

    for (int i = 0; i < 3; ++i)
    {
        const float offset = 0.25f + 0.25f * static_cast<float> (i);
        sketch::stroke (g, sketch::line ({ w * offset, h - 1.0f }, { w - 1.0f, h * offset },
                                         sketch::seedFrom ("resizer") + static_cast<juce::uint32> (i), 0.4f, 0.0f),
                        1.6f);
    }
}

juce::Label* LookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = juce::LookAndFeel_V4::createSliderTextBox (slider);
    label->setFont (uiFont (15.0f));
    label->setColour (juce::Label::textColourId, slider.findColour (juce::Slider::textBoxTextColourId));
    label->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    label->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    return label;
}

} // namespace wavesketch::theme
