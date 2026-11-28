#include "WaveformEditor.h"
#include "Sketch.h"
#include "Theme.h"
#include "dsp/WaveformOps.h"

using namespace wavesketch;

namespace
{
    constexpr float kPaddingX = 30.0f; // place pour les repères « 0 » et « T » à gauche et à droite
    constexpr float kPaddingY = 16.0f;
    constexpr float kPointRadius = 5.5f;
    constexpr float kPointHitRadius = 10.0f;
    constexpr float kMinPointGap = 1.0f / kTableSize;
}

WaveformEditor::WaveformEditor (WaveSketchProcessor& p)
    : audioProcessor (p), state (p.getWaveformState())
{
    setMouseCursor (juce::MouseCursor::CrosshairCursor);
    audioProcessor.addChangeListener (this);
}

WaveformEditor::~WaveformEditor()
{
    audioProcessor.removeChangeListener (this);
}

void WaveformEditor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    // Pendant un geste, c'est la copie locale qui fait foi.
    if (gestureActive)
        return;

    state = audioProcessor.getWaveformState();
    hoveredPoint = -1;
    repaint();
}

//==============================================================================
juce::Rectangle<float> WaveformEditor::getPlotArea() const
{
    return getLocalBounds().toFloat().reduced (kPaddingX, kPaddingY);
}

float WaveformEditor::xToIndex (float x) const
{
    return juce::jlimit (0.0f, static_cast<float> (kTableSize - 1), xToPhase (x) * static_cast<float> (kTableSize));
}

float WaveformEditor::xToPhase (float x) const
{
    const auto area = getPlotArea();
    return juce::jlimit (0.0f, 1.0f - kMinPointGap, (x - area.getX()) / area.getWidth());
}

float WaveformEditor::yToValue (float y) const
{
    const auto area = getPlotArea();
    return juce::jlimit (-1.0f, 1.0f, (area.getCentreY() - y) / (area.getHeight() * 0.5f));
}

juce::Point<float> WaveformEditor::pointToScreen (const ControlPoint& p) const
{
    const auto area = getPlotArea();
    return { area.getX() + p.x * area.getWidth(), area.getCentreY() - p.y * area.getHeight() * 0.5f };
}

int WaveformEditor::findPointAt (juce::Point<float> position) const
{
    if (state.mode != EditMode::points)
        return -1;

    int best = -1;
    float bestDistance = kPointHitRadius;

    for (size_t i = 0; i < state.points.size(); ++i)
    {
        const float d = pointToScreen (state.points[i]).getDistanceFrom (position);
        if (d <= bestDistance)
        {
            bestDistance = d;
            best = static_cast<int> (i);
        }
    }

    return best;
}

//==============================================================================
void WaveformEditor::beginGesture()
{
    gestureActive = true;
    stateBeforeGesture = state;
}

void WaveformEditor::pushLiveState()
{
    audioProcessor.setWaveformState (state);
    repaint();
}

void WaveformEditor::mouseDown (const juce::MouseEvent& e)
{
    if (state.mode == EditMode::points)
    {
        const int hit = findPointAt (e.position);

        if (e.mods.isPopupMenu())
        {
            if (hit >= 0)
                deletePoint (hit);
            return;
        }

        beginGesture();

        if (hit >= 0)
        {
            draggedPoint = hit;
            gestureName = language->tr (i18n::Text::actionMovePoint);
        }
        else if (state.points.size() < static_cast<size_t> (WaveformState::kMaxPoints))
        {
            // Nouveau point à la position du clic, inséré à sa place (les points restent triés).
            const ControlPoint newPoint { xToPhase (e.position.x), yToValue (e.position.y) };
            auto points = state.points;
            points.push_back (newPoint);
            state = WaveformState::fromPoints (std::move (points));

            draggedPoint = -1;
            for (size_t i = 0; i < state.points.size(); ++i)
                if (state.points[i] == newPoint)
                    draggedPoint = static_cast<int> (i);

            gestureName = language->tr (i18n::Text::actionAddPoint);
            pushLiveState();
        }

        hoveredPoint = draggedPoint;
        return;
    }

    if (! e.mods.isLeftButtonDown())
        return;

    beginGesture();
    gestureName = language->tr (i18n::Text::actionDraw);

    // Un simple clic modifie la largeur d'un pixel autour du curseur.
    const float index = xToIndex (e.position.x);
    const float value = yToValue (e.position.y);
    const float halfPixel = 0.5f * static_cast<float> (kTableSize) / juce::jmax (1.0f, getPlotArea().getWidth());
    ops::drawLine (state.samples, index - halfPixel, value, index + halfPixel, value);

    lastIndex = index;
    lastValue = value;
    pushLiveState();
}

void WaveformEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (! gestureActive)
        return;

    if (state.mode == EditMode::points)
    {
        if (draggedPoint >= 0)
            movePoint (draggedPoint, e.position);
    }
    else
    {
        freehandDrawTo (e.position);
    }
}

void WaveformEditor::mouseUp (const juce::MouseEvent&)
{
    if (! gestureActive)
        return;

    gestureActive = false;
    draggedPoint = -1;
    audioProcessor.commitWaveformGesture (stateBeforeGesture, gestureName);
}

void WaveformEditor::mouseMove (const juce::MouseEvent& e)
{
    const int hit = findPointAt (e.position);
    if (hit != hoveredPoint)
    {
        hoveredPoint = hit;
        setMouseCursor (hit >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::CrosshairCursor);
        repaint();
    }
}

void WaveformEditor::mouseExit (const juce::MouseEvent&)
{
    if (hoveredPoint >= 0 && ! gestureActive)
    {
        hoveredPoint = -1;
        repaint();
    }
}

void WaveformEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (gestureActive)
        return;

    if (const int hit = findPointAt (e.position); hit >= 0)
        deletePoint (hit);
}

//==============================================================================
void WaveformEditor::freehandDrawTo (juce::Point<float> position)
{
    // Interpolation entre la position précédente et la nouvelle : pas de trou si la souris va vite.
    const float index = xToIndex (position.x);
    const float value = yToValue (position.y);
    ops::drawLine (state.samples, lastIndex, lastValue, index, value);

    lastIndex = index;
    lastValue = value;
    pushLiveState();
}

void WaveformEditor::movePoint (int index, juce::Point<float> position)
{
    auto points = state.points;
    const auto i = static_cast<size_t> (index);

    // Un point ne peut pas dépasser ses voisins : l'ordre reste le même pendant tout le déplacement.
    const float minX = i > 0 ? points[i - 1].x + kMinPointGap : 0.0f;
    const float maxX = i + 1 < points.size() ? points[i + 1].x - kMinPointGap : 1.0f - kMinPointGap;

    points[i].x = juce::jlimit (minX, juce::jmax (minX, maxX), xToPhase (position.x));
    points[i].y = yToValue (position.y);

    state.points = points;
    state.samples = renderPoints (points);
    pushLiveState();
}

void WaveformEditor::deletePoint (int index)
{
    if (state.points.size() <= static_cast<size_t> (WaveformState::kMinPoints))
        return;

    auto points = state.points;
    points.erase (points.begin() + index);
    hoveredPoint = -1;
    audioProcessor.applyWaveformChange (WaveformState::fromPoints (std::move (points)), language->tr (i18n::Text::actionDeletePoint));
}

//==============================================================================
void WaveformEditor::paint (juce::Graphics& g)
{
    const auto& p = theme::paletteOf (*this);
    const auto bounds = getLocalBounds().toFloat();
    const auto area = getPlotArea();

    if (! p.handDrawn)
    {
        g.setColour (p.panel);
        g.fillRoundedRectangle (bounds, 8.0f);
        g.setColour (p.outline);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 8.0f, 1.0f);
    }

    paintGrid (g, area, p);
    paintCurve (g, area, p);

    if (state.mode == EditMode::points)
        paintPoints (g, p);

    if (p.handDrawn)
    {
        // Le cadre du croquis : un carré au feutre épais, dont les coins se croisent.
        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (area.expanded (3.0f), sketch::seedFrom ("waveform-frame"), 1.6f, 6.0f), 2.8f);
    }

    // Repères « 0 » (ligne du zéro, à gauche) et « T » (fin de la période, à droite).
    g.setColour (p.handDrawn ? p.ink : p.textDim);
    g.setFont (theme::titleFont (p, 15.0f));
    g.drawText ("0", juce::Rectangle<float> (0.0f, area.getCentreY() - 12.0f, area.getX() - 6.0f, 24.0f),
                juce::Justification::centredRight);
    g.drawText ("T", juce::Rectangle<float> (area.getRight() + 6.0f, area.getCentreY() - 30.0f,
                                             bounds.getRight() - area.getRight() - 6.0f, 24.0f),
                juce::Justification::centredLeft);

    // Aide discrète en haut à gauche, rappelant les gestes du mode actuel.
    const auto hint = language->tr (state.mode == EditMode::points ? i18n::Text::hintPoints : i18n::Text::hintFreehand);
    const auto hintFont = p.handDrawn ? theme::handFont (13.0f) : theme::uiFont (12.5f);
    const float hintWidth = juce::GlyphArrangement::getStringWidth (hintFont, hint) + 14.0f;
    const auto hintArea = juce::Rectangle<float> (area.getX() + 6.0f, area.getY() + 6.0f,
                                                  juce::jmin (hintWidth, area.getWidth() - 12.0f), p.handDrawn ? 24.0f : 20.0f);

    g.setColour ((p.handDrawn ? p.background : p.panel).withAlpha (0.85f)); // la courbe ne gêne pas la lecture
    g.fillRoundedRectangle (hintArea, 4.0f);
    g.setColour (p.textDim);
    g.setFont (hintFont);
    g.drawText (hint, hintArea.reduced (7.0f, 0.0f), juce::Justification::centredLeft, true);
}

void WaveformEditor::paintGrid (juce::Graphics& g, juce::Rectangle<float> area, const theme::Palette& p) const
{
    const float midY = area.getCentreY();
    const float halfHeight = area.getHeight() * 0.5f;

    // 16 divisions horizontales (traits plus marqués aux quarts), repères à ±0,5 et ±1.
    for (int i = 0; i <= 16; ++i)
    {
        g.setColour (i % 4 == 0 ? p.gridStrong : p.grid);
        g.drawVerticalLine (juce::roundToInt (area.getX() + area.getWidth() * static_cast<float> (i) / 16.0f),
                            area.getY(), area.getBottom());
    }

    for (float level : { -1.0f, -0.5f, 0.5f, 1.0f })
    {
        g.setColour (std::abs (level) == 1.0f ? p.gridStrong : p.grid);
        g.drawHorizontalLine (juce::roundToInt (midY - level * halfHeight), area.getX(), area.getRight());
    }

    if (p.handDrawn)
    {
        // Ligne du zéro en pointillés, comme sur le croquis.
        const auto zero = sketch::line ({ area.getX(), midY }, { area.getRight(), midY }, sketch::seedFrom ("zero-line"), 0.8f, 0.0f);
        juce::Path dashed;
        const float dashes[] = { 7.0f, 7.0f };
        juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)
            .createDashedStroke (dashed, zero, dashes, 2);
        g.setColour (p.zeroLine);
        g.fillPath (dashed);
        return;
    }

    g.setColour (p.zeroLine);
    g.drawHorizontalLine (juce::roundToInt (midY), area.getX(), area.getRight());
}

void WaveformEditor::paintCurve (juce::Graphics& g, juce::Rectangle<float> area, const theme::Palette& p) const
{
    const float midY = area.getCentreY();
    const float halfHeight = area.getHeight() * 0.5f;

    // Un sommet par pixel environ (min et max des échantillons de la colonne) : la courbe garde
    // ses détails fins, et le tracé reste léger même pendant un dessin rapide.
    const int columns = juce::jlimit (2, kTableSize, juce::roundToInt (area.getWidth()));
    juce::Path curve;

    const auto addVertex = [&] (float x, float value, bool first)
    {
        const float y = midY - value * halfHeight;
        if (first) curve.startNewSubPath (x, y);
        else       curve.lineTo (x, y);
    };

    for (int c = 0; c < columns; ++c)
    {
        const int start = c * kTableSize / columns;
        const int end = juce::jmax (start + 1, (c + 1) * kTableSize / columns);
        const float x = area.getX() + area.getWidth() * static_cast<float> (start) / static_cast<float> (kTableSize);

        if (end - start == 1)
        {
            addVertex (x, state.samples[static_cast<size_t> (start)], c == 0);
            continue;
        }

        // Plusieurs échantillons dans la colonne : on garde le premier, le min, le max, dans l'ordre.
        int lo = start, hi = start;
        for (int i = start; i < end; ++i)
        {
            if (state.samples[static_cast<size_t> (i)] < state.samples[static_cast<size_t> (lo)]) lo = i;
            if (state.samples[static_cast<size_t> (i)] > state.samples[static_cast<size_t> (hi)]) hi = i;
        }

        const float columnWidth = area.getWidth() / static_cast<float> (columns);
        addVertex (x, state.samples[static_cast<size_t> (start)], c == 0);
        const int a = juce::jmin (lo, hi), b = juce::jmax (lo, hi);
        for (int i : { a, b })
            if (i != start)
                addVertex (x + columnWidth * static_cast<float> (i - start) / static_cast<float> (end - start),
                           state.samples[static_cast<size_t> (i)], false);
    }

    addVertex (area.getRight(), state.samples[0], false); // retour au début : la période boucle

    juce::Path fill (curve);
    fill.lineTo (area.getRight(), midY);
    fill.lineTo (area.getX(), midY);
    fill.closeSubPath();

    g.setColour (p.curve.withAlpha (p.handDrawn ? 0.08f : 0.12f));
    g.fillPath (fill);

    g.setColour (state.mode == EditMode::points ? p.curve.withAlpha (0.85f) : p.curve);
    g.strokePath (curve, juce::PathStrokeType (p.handDrawn ? 2.6f : 2.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void WaveformEditor::paintPoints (juce::Graphics& g, const theme::Palette& p) const
{
    for (size_t i = 0; i < state.points.size(); ++i)
    {
        const auto centre = pointToScreen (state.points[i]);
        const bool highlighted = static_cast<int> (i) == hoveredPoint || static_cast<int> (i) == draggedPoint;
        const float r = highlighted ? kPointRadius + 2.0f : kPointRadius;
        const auto disc = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre);

        if (p.handDrawn)
        {
            // Petit rond au stylo rouge, rempli quand on le survole.
            g.setColour (highlighted ? p.points.withAlpha (0.45f) : p.background);
            g.fillEllipse (disc);
            g.setColour (p.points);
            sketch::stroke (g, sketch::ellipse (disc, static_cast<juce::uint32> (i) * 977u + 5u, 0.06f), 2.2f);
            continue;
        }

        g.setColour (p.panel);
        g.fillEllipse (disc.expanded (1.5f));
        g.setColour (highlighted ? p.points.brighter (0.3f) : p.points);
        g.fillEllipse (disc);
    }
}
