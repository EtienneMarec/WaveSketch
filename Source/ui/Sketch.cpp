#include "Sketch.h"
#include "UiResources.h"

#include <cmath>
#include <vector>

namespace wavesketch::sketch
{

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    constexpr float pi = juce::MathConstants<float>::pi;

    // Bruit doux et déterministe : somme de quelques sinus aux phases tirées de la graine.
    struct Noise
    {
        explicit Noise (juce::uint32 seed)
        {
            juce::Random random (static_cast<juce::int64> (seed) * 7919 + 13);
            for (int i = 0; i < 3; ++i)
                phase[i] = random.nextFloat() * twoPi;

            frequency[0] = 0.8f + random.nextFloat() * 0.6f;
            frequency[1] = 2.2f + random.nextFloat() * 1.3f;
            frequency[2] = 5.0f + random.nextFloat() * 3.0f;
        }

        float at (float t) const noexcept
        {
            return 0.6f * std::sin (twoPi * frequency[0] * t + phase[0])
                 + 0.3f * std::sin (twoPi * frequency[1] * t + phase[1])
                 + 0.1f * std::sin (twoPi * frequency[2] * t + phase[2]);
        }

        float phase[3] {}, frequency[3] {};
    };

    // Relie les points par des courbes douces (milieux + courbes quadratiques).
    void addSmoothCurve (juce::Path& path, const std::vector<juce::Point<float>>& points)
    {
        if (points.size() < 2)
            return;

        path.startNewSubPath (points.front());

        for (size_t i = 1; i + 1 < points.size(); ++i)
        {
            const auto mid = (points[i] + points[i + 1]) * 0.5f;
            path.quadraticTo (points[i], mid);
        }

        path.lineTo (points.back());
    }
}

juce::uint32 seedFrom (const juce::String& id) noexcept
{
    return static_cast<juce::uint32> (id.hashCode64() & 0xffffffff);
}

juce::Path line (juce::Point<float> a, juce::Point<float> b, juce::uint32 seed, float wobble, float overshoot)
{
    juce::Path path;
    const auto delta = b - a;
    const float length = delta.getDistanceFromOrigin();

    if (length < 0.5f)
        return path;

    juce::Random random (static_cast<juce::int64> (seed) * 31 + 7);
    const auto direction = delta / length;
    const juce::Point<float> normal { -direction.y, direction.x };

    // Un trait à main levée dépasse souvent un peu (ou s'arrête juste avant) aux extrémités.
    const float startExtension = (random.nextFloat() * 1.3f - 0.3f) * overshoot;
    const float endExtension = (random.nextFloat() * 1.3f - 0.3f) * overshoot;
    const auto start = a - direction * startExtension;
    const auto end = b + direction * endExtension;

    // Léger « ventre » sur toute la longueur + petit tremblement.
    const float bow = (random.nextFloat() - 0.5f) * wobble * 1.6f;
    const Noise noise (seed);
    const float amplitude = juce::jmin (wobble, length * 0.03f + 0.3f);

    const int count = juce::jlimit (3, 80, static_cast<int> (length / 10.0f));
    std::vector<juce::Point<float>> points;
    points.reserve (static_cast<size_t> (count + 1));

    for (int i = 0; i <= count; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (count);
        const float offset = noise.at (t) * amplitude * 0.6f + bow * std::sin (pi * t);
        points.push_back (start + (end - start) * t + normal * offset);
    }

    addSmoothCurve (path, points);
    return path;
}

juce::Path rectangle (juce::Rectangle<float> area, juce::uint32 seed, float wobble, float overshoot)
{
    juce::Random random (static_cast<juce::int64> (seed) * 17 + 3);
    const auto jitter = [&] (juce::Point<float> p)
    {
        return p + juce::Point<float> ((random.nextFloat() - 0.5f) * wobble, (random.nextFloat() - 0.5f) * wobble);
    };

    const auto topLeft = jitter (area.getTopLeft());
    const auto topRight = jitter (area.getTopRight());
    const auto bottomRight = jitter (area.getBottomRight());
    const auto bottomLeft = jitter (area.getBottomLeft());

    juce::Path path;
    path.addPath (line (topLeft, topRight, seed + 1, wobble, overshoot));
    path.addPath (line (topRight, bottomRight, seed + 2, wobble, overshoot));
    path.addPath (line (bottomRight, bottomLeft, seed + 3, wobble, overshoot));
    path.addPath (line (bottomLeft, topLeft, seed + 4, wobble, overshoot));
    return path;
}

juce::Path ellipse (juce::Rectangle<float> area, juce::uint32 seed, float wobble)
{
    juce::Random random (static_cast<juce::int64> (seed) * 13 + 5);
    const Noise noise (seed);
    const auto centre = area.getCentre();
    const float rx = area.getWidth() * 0.5f, ry = area.getHeight() * 0.5f;

    // Un seul geste qui fait un peu plus d'un tour et finit légèrement à côté de son départ.
    const float startAngle = random.nextFloat() * twoPi;
    const float sweep = twoPi + 0.15f + random.nextFloat() * 0.25f;
    const float drift = 0.015f + random.nextFloat() * 0.02f;

    std::vector<juce::Point<float>> points;
    constexpr int count = 56;

    for (int i = 0; i <= count; ++i)
    {
        const float t = static_cast<float> (i) / count;
        const float angle = startAngle + sweep * t;
        const float scale = 1.0f + wobble * noise.at (t) + drift * (t - 0.5f);
        points.push_back ({ centre.x + rx * scale * std::sin (angle), centre.y - ry * scale * std::cos (angle) });
    }

    juce::Path path;
    addSmoothCurve (path, points);
    return path;
}

juce::Path arc (juce::Point<float> centre, float radius, float startAngle, float endAngle, juce::uint32 seed, float wobble)
{
    juce::Path path;
    const float sweep = endAngle - startAngle;
    if (std::abs (sweep) < 0.01f || radius <= 0.0f)
        return path;

    const Noise noise (seed);
    const int count = juce::jlimit (4, 64, static_cast<int> (std::abs (sweep) * radius / 6.0f));
    std::vector<juce::Point<float>> points;

    for (int i = 0; i <= count; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (count);
        const float angle = startAngle + sweep * t;
        const float r = radius + noise.at (t) * wobble;
        points.push_back (centre.getPointOnCircumference (r, angle));
    }

    addSmoothCurve (path, points);
    return path;
}

void stroke (juce::Graphics& g, const juce::Path& path, float thickness)
{
    g.strokePath (path, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void hatch (juce::Graphics& g, const juce::Path& shape, juce::uint32 seed, float spacing, float thickness)
{
    const auto bounds = shape.getBounds();
    juce::Graphics::ScopedSaveState saveState (g);
    g.reduceClipRegion (shape);

    int index = 0;

    for (float offset = -bounds.getHeight(); offset < bounds.getWidth(); offset += spacing)
    {
        const juce::Point<float> a { bounds.getX() + offset, bounds.getBottom() };
        const juce::Point<float> b { bounds.getX() + offset + bounds.getHeight(), bounds.getY() };
        stroke (g, line (a, b, seed + static_cast<juce::uint32> (index++), 0.6f, 0.0f), thickness);
    }
}

juce::Image paperTexture()
{
    // Gardée par les ressources partagées de l'interface (voir UiResources.h).
    return juce::SharedResourcePointer<UiResources>()->paperTexture;
}

} // namespace wavesketch::sketch
