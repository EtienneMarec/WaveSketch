#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

// Traduction de l'interface : français et anglais.
// Les noms des paramètres automatisables (Attack, Volume...) restent identiques dans les deux
// langues : l'hôte (Ableton) les enregistre dans les projets et ils ne doivent pas changer.
namespace wavesketch::i18n
{

enum class Language
{
    french,
    english
};

enum class Text
{
    appSubtitle,
    languageTooltip,

    modeFreehand, modeFreehandTooltip,
    modePoints, modePointsTooltip,

    presets, presetsTooltip,
    open, openTooltip,
    save, saveTooltip,
    undo, undoTooltip, undoTooltipWithAction,
    redo, redoTooltip, redoTooltipWithAction,

    shapeSine, shapeTriangle, shapeSaw, shapeSquare, shapeTooltip,
    smooth, smoothTooltip,
    invert, invertTooltip,
    reset, resetTooltip,
    bendTooltip,

    panelEnvelope, panelOutput,
    hintFreehand, hintPoints,

    actionShape, actionPreset, actionOpenFile,
    actionPointsMode, actionFreehandMode,
    actionDraw, actionAddPoint, actionMovePoint, actionDeletePoint,

    dialogOpenTitle, dialogSaveTitle,
    errorNotXml, errorInvalidWaveform, errorCannotWrite,

    count
};

// Texte dans la langue demandée. Les textes contenant {name} ou {file} se complètent avec
// juce::String::replace().
juce::String translate (Text, Language);

// Langue par défaut : celle de Windows si c'est le français, sinon l'anglais.
Language getSystemLanguage();

// Langue choisie par l'utilisateur, commune à toutes les instances du plugin et mémorisée
// d'une session à l'autre (fichier %APPDATA%\WaveSketch\WaveSketch.settings).
// À utiliser via juce::SharedResourcePointer<LanguageSettings>, depuis le message thread.
class LanguageSettings final : public juce::ChangeBroadcaster
{
public:
    LanguageSettings();                                  // fichier de réglages standard
    explicit LanguageSettings (const juce::File& settingsFile); // fichier précis (tests)

    Language getLanguage() const noexcept { return language; }

    // persist = false : change la langue sans l'écrire sur le disque (captures d'écran, tests).
    void setLanguage (Language newLanguage, bool persist = true);

    juce::String tr (Text text) const { return translate (text, language); }

private:
    void load();

    std::unique_ptr<juce::PropertiesFile> settings;
    Language language = Language::english;

    JUCE_DECLARE_NON_COPYABLE (LanguageSettings)
};

} // namespace wavesketch::i18n
