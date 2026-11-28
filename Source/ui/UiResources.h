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

    // Police dessinée à la main, en deux fichiers (75 caractères maximum chacun) :
    //  - la première : lettres, accents et ponctuation de base ;
    //  - la seconde (« Myfont2 ») : chiffres et symboles. Elle est utilisée automatiquement pour
    //    les caractères absents de la première, tant que ce pointeur la garde chargée.
    juce::Typeface::Ptr handTypeface;       // nullptr si le fichier est illisible
    juce::Typeface::Ptr handSymbolsTypeface;
    juce::Image paperTexture;               // petite mosaïque de grain de papier

    static constexpr const char* handSymbolsFamily = "Myfont2";
};

} // namespace wavesketch
