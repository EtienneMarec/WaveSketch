#include "IconButton.h"
#include "Sketch.h"

namespace wavesketch
{

namespace
{
    // Les icônes sont décrites dans un carré de 0 à 1, puis agrandies à la taille du bouton.
    juce::Path pencilIcon()
    {
        juce::Path p;
        // Corps du crayon en diagonale, pointe en bas à gauche
        p.startNewSubPath (0.70f, 0.18f);
        p.lineTo (0.82f, 0.30f);
        p.lineTo (0.38f, 0.74f);
        p.lineTo (0.26f, 0.62f);
        p.closeSubPath();
        // Pointe
        p.startNewSubPath (0.26f, 0.62f);
        p.lineTo (0.20f, 0.80f);
        p.lineTo (0.38f, 0.74f);
        // Bague de la gomme
        p.startNewSubPath (0.63f, 0.25f);
        p.lineTo (0.75f, 0.37f);
        return p;
    }

    juce::Path pointsCurveIcon()
    {
        juce::Path p;
        p.startNewSubPath (0.18f, 0.62f);
        p.cubicTo (0.32f, 0.20f, 0.46f, 0.22f, 0.52f, 0.50f);
        p.cubicTo (0.58f, 0.78f, 0.72f, 0.80f, 0.84f, 0.38f);
        return p;
    }

    juce::Path moonIcon()
    {
        juce::Path p;
        p.addCentredArc (0.5f, 0.5f, 0.28f, 0.28f, 0.0f, 0.35f, juce::MathConstants<float>::twoPi - 0.35f, true);
        p.addCentredArc (0.62f, 0.42f, 0.22f, 0.22f, 0.0f, juce::MathConstants<float>::twoPi - 0.55f, 0.55f + 0.0f, false);
        return p;
    }

    juce::Path paperIcon()
    {
        juce::Path p;
        // Feuille avec un coin plié
        p.startNewSubPath (0.30f, 0.20f);
        p.lineTo (0.58f, 0.20f);
        p.lineTo (0.72f, 0.34f);
        p.lineTo (0.72f, 0.80f);
        p.lineTo (0.30f, 0.80f);
        p.closeSubPath();
        p.startNewSubPath (0.58f, 0.20f);
        p.lineTo (0.58f, 0.34f);
        p.lineTo (0.72f, 0.34f);
        // Deux lignes d'écriture
        p.startNewSubPath (0.38f, 0.50f);
        p.lineTo (0.62f, 0.50f);
        p.startNewSubPath (0.38f, 0.63f);
        p.lineTo (0.58f, 0.63f);
        return p;
    }

    juce::Path settingsIcon()
    {
        // Trois curseurs de table de mixage
        juce::Path p;
        const float knobs[] = { 0.58f, 0.36f, 0.50f };
        for (int i = 0; i < 3; ++i)
        {
            const float x = 0.32f + 0.18f * static_cast<float> (i);
            p.startNewSubPath (x, 0.24f);
            p.lineTo (x, 0.76f);
            p.startNewSubPath (x - 0.07f, knobs[i]);
            p.lineTo (x + 0.07f, knobs[i]);
        }
        return p;
    }

    juce::Path minimiseIcon()
    {
        juce::Path p;
        p.startNewSubPath (0.30f, 0.62f);
        p.lineTo (0.70f, 0.62f);
        return p;
    }

    juce::Path closeIcon()
    {
        juce::Path p;
        p.startNewSubPath (0.33f, 0.33f);
        p.lineTo (0.67f, 0.67f);
        p.startNewSubPath (0.67f, 0.33f);
        p.lineTo (0.33f, 0.67f);
        return p;
    }
}

void IconButton::paintButton (juce::Graphics& g, bool isMouseOver, bool isButtonDown)
{
    const auto& p = theme::paletteOf (*this);
    const float size = static_cast<float> (juce::jmin (getWidth(), getHeight()));
    const auto circle = juce::Rectangle<float> (size, size).withCentre (getLocalBounds().toFloat().getCentre()).reduced (3.0f);

    juce::Path shape;
    switch (icon)
    {
        case Icon::pencil: shape = pencilIcon(); break;
        case Icon::points: shape = pointsCurveIcon(); break;
        case Icon::moon:   shape = moonIcon(); break;
        case Icon::paper:    shape = paperIcon(); break;
        case Icon::settings: shape = settingsIcon(); break;
        case Icon::minimise: shape = minimiseIcon(); break;
        case Icon::close:    shape = closeIcon(); break;
    }

    shape.applyTransform (juce::AffineTransform::scale (circle.getWidth(), circle.getHeight())
                              .translated (circle.getX(), circle.getY()));

    // Lune : un disque plein « croqué » par un second disque de la couleur du fond.
    const auto drawMoon = [&] (juce::Colour ink, juce::Colour under)
    {
        const float r = circle.getWidth() * 0.27f;
        const auto c = circle.getCentre();
        g.setColour (ink);
        g.fillEllipse (juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
        g.setColour (under);
        g.fillEllipse (juce::Rectangle<float> (r * 1.7f, r * 1.7f).withCentre (c.translated (r * 0.55f, -r * 0.45f)));
    };

    if (p.handDrawn)
    {
        const auto under = isMouseOver || isButtonDown ? p.highlight.withAlpha (isButtonDown ? 0.8f : 0.5f)
                                                       : juce::Colours::transparentBlack;
        if (! under.isTransparent())
        {
            g.setColour (under);
            g.fillEllipse (circle.reduced (2.0f));
        }

        g.setColour (p.ink);
        sketch::stroke (g, sketch::ellipse (circle, sketch::seedFrom (getName())), 2.0f);

        if (icon == Icon::moon)
            drawMoon (p.ink, under.isTransparent() ? p.background : p.background.overlaidWith (under));
        else
            sketch::stroke (g, shape, 2.0f);

        if (icon == Icon::points)
            for (auto pt : { juce::Point<float> (0.18f, 0.62f), juce::Point<float> (0.52f, 0.50f), juce::Point<float> (0.84f, 0.38f) })
            {
                const auto c = juce::Point<float> (circle.getX() + pt.x * circle.getWidth(), circle.getY() + pt.y * circle.getHeight());
                g.setColour (p.points);
                g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (c));
            }

        return;
    }

    const auto fill = isButtonDown ? p.panelRaised.brighter (0.12f) : (isMouseOver ? p.panelRaised.brighter (0.06f) : p.panelRaised);
    g.setColour (fill);
    g.fillEllipse (circle);
    g.setColour (p.outline);
    g.drawEllipse (circle, 1.0f);

    if (icon == Icon::moon)
    {
        drawMoon (p.text, fill);
        return;
    }

    g.setColour (p.text);
    g.strokePath (shape, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (icon == Icon::points)
        for (auto pt : { juce::Point<float> (0.18f, 0.62f), juce::Point<float> (0.52f, 0.50f), juce::Point<float> (0.84f, 0.38f) })
        {
            g.setColour (p.points);
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f)
                               .withCentre ({ circle.getX() + pt.x * circle.getWidth(), circle.getY() + pt.y * circle.getHeight() }));
        }
}

} // namespace wavesketch
