#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "UiResources.h"

// Apparence de l'interface. Deux thèmes :
//  - papier (thème principal) : schéma « dessiné à la main », encre noire sur papier, d'après
//    le croquis d'origine du plugin ;
//  - sombre : l'interface sombre et épurée d'origine.
// Tout est dessiné en vectoriel (aucune image bitmap à part le grain du papier), donc l'affichage
// reste net quelle que soit la mise à l'échelle de Windows (125 %, 150 %...).
namespace wavesketch::theme
{

enum class ThemeId
{
    paper,
    dark
};

struct Palette
{
    ThemeId id;
    bool handDrawn;          // tracés tremblés + police manuscrite
    juce::Colour background;  // fond de la fenêtre
    juce::Colour panel;       // fond des panneaux
    juce::Colour panelRaised; // boutons, menus, info-bulles
    juce::Colour outline;     // contours (thème sombre)
    juce::Colour ink;         // encre des traits (thème papier)
    juce::Colour text;
    juce::Colour textDim;
    juce::Colour accent;      // potentiomètres, éléments actifs
    juce::Colour highlight;   // bouton enfoncé (surligneur en thème papier)
    juce::Colour curve;       // courbe de la waveform
    juce::Colour points;      // points de contrôle
    juce::Colour grid, gridStrong, zeroLine;
    juce::Colour whiteKey, blackKey;
};

const Palette& getPalette (ThemeId);

// Palette du LookAndFeel qui dessine ce composant (thème papier si ce n'est pas le nôtre).
const Palette& paletteOf (juce::Component&);

// Police manuscrite des titres, boutons et étiquettes (dessinée à la main, intégrée au plugin).
juce::Font handFont (float height);

// Police nette, pour les valeurs chiffrées et les info-bulles (lisible même en petit).
juce::Font uiFont (float height, bool bold = false);

// Police des textes « de titre » selon le thème (manuscrite ou nette).
juce::Font titleFont (const Palette&, float height, bool bold = false);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    explicit LookAndFeel (ThemeId = ThemeId::paper);

    void setTheme (ThemeId);
    const Palette& getPalette() const noexcept { return *palette; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool isMouseOverButton, bool isButtonDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;

    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    juce::Font getPopupMenuFont() override;

    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;
    void drawCornerResizer (juce::Graphics&, int width, int height, bool isMouseOver, bool isMouseDragging) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;

private:
    void applyColours();

    // Garde la police et la texture en vie tant que l'interface existe (voir UiResources.h).
    juce::SharedResourcePointer<UiResources> resources;
    const Palette* palette;
};

} // namespace wavesketch::theme
