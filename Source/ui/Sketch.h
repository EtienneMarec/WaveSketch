#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// Tracés « dessinés à la main » : lignes légèrement tremblées qui dépassent un peu aux coins,
// cercles qui ne se referment pas tout à fait... comme un schéma au feutre.
//
// Le tremblement est calculé à partir d'une « graine » (seed) : avec la même graine, on obtient
// toujours exactement le même tracé. L'interface ne « bouge » donc pas à chaque rafraîchissement,
// et chaque élément garde sa propre petite imperfection. Tout reste vectoriel : net à toutes
// les tailles et mises à l'échelle de Windows.
namespace wavesketch::sketch
{

// Graine stable à partir d'un nom (ex. "bouton-sinus").
juce::uint32 seedFrom (const juce::String& id) noexcept;

// wobble = amplitude du tremblement en pixels ; overshoot = dépassement maximal aux extrémités.
juce::Path line (juce::Point<float> a, juce::Point<float> b, juce::uint32 seed,
                 float wobble = 1.1f, float overshoot = 3.0f);

juce::Path rectangle (juce::Rectangle<float> area, juce::uint32 seed, float wobble = 1.1f, float overshoot = 3.0f);

// Ellipse tracée d'un seul geste, qui se chevauche légèrement à la fin.
juce::Path ellipse (juce::Rectangle<float> area, juce::uint32 seed, float wobble = 0.025f);

// Arc de cercle (angles en radians, 0 = midi, sens horaire comme dans JUCE).
juce::Path arc (juce::Point<float> centre, float radius, float startAngle, float endAngle,
                juce::uint32 seed, float wobble = 0.8f);

// Trait de feutre : extrémités arrondies.
void stroke (juce::Graphics&, const juce::Path&, float thickness);

// Remplit une zone avec des hachures en diagonale (pour les éléments « coloriés »).
void hatch (juce::Graphics&, const juce::Path& shape, juce::uint32 seed, float spacing, float thickness);

// Petite texture de grain de papier, à répéter en mosaïque sur le fond.
juce::Image paperTexture();

} // namespace wavesketch::sketch
