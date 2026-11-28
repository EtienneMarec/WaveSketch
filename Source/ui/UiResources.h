#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace wavesketch
{

// Ressources graphiques partagées : la police manuscrite et le grain du papier.
//
// À utiliser via juce::SharedResourcePointer<UiResources> : elles sont créées à l'ouverture de
// la première fenêtre du plugin et libérées (sur le message thread) à la fermeture de la dernière.
// Surtout pas dans des variables « static » : celles-ci seraient détruites pendant le déchargement
// de la DLL du plugin, moment où libérer une police Windows (DirectWrite) peut bloquer l'hôte.
struct UiResources
{
    UiResources();

    juce::Typeface::Ptr handTypeface; // police dessinée à la main (nullptr si illisible)
    juce::Image paperTexture;         // petite mosaïque de grain de papier
};

} // namespace wavesketch
