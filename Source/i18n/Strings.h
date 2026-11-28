#pragma once

#include <juce_core/juce_core.h>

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
    themeTooltipToPaper, themeTooltipToDark,

    modeFreehand, modeFreehandTooltip,
    modePoints, modePointsTooltip,
    modeSwitchToPoints, modeSwitchToFreehand,
    labelWaveform,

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

    windowSettings, windowMinimise, windowClose,

    dialogOpenTitle, dialogSaveTitle,
    errorNotXml, errorInvalidWaveform, errorCannotWrite,

    count
};

// Texte dans la langue demandée. Les textes contenant {name} ou {file} se complètent avec
// juce::String::replace().
juce::String translate (Text, Language);

// Langue par défaut : celle de Windows si c'est le français, sinon l'anglais.
Language getSystemLanguage();

} // namespace wavesketch::i18n
