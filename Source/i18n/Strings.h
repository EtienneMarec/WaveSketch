#pragma once

#include <juce_core/juce_core.h>

// UI translation: French and English.
// The names of the automatable parameters (Attack, Volume...) are the same in both
// languages: the host (Ableton) saves them in projects and they must not change.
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

// Text in the requested language. Texts containing {name} or {file} are completed with
// juce::String::replace().
juce::String translate (Text, Language);

// Default language: the Windows language if it is French, otherwise English.
Language getSystemLanguage();

} // namespace wavesketch::i18n
