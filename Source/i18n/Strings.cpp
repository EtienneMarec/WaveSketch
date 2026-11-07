#include "Strings.h"

#include <array>

namespace wavesketch::i18n
{

namespace
{
    struct Entry
    {
        Text id;
        const char* french;
        const char* english;
    };

    // Chaque texte avec ses deux traductions (fichier en UTF-8).
    constexpr Entry entries[] = {
        { Text::appSubtitle,           "synthé à waveform dessinée",  "hand-drawn waveform synth" },
        { Text::languageTooltip,       "Langue de l'interface",       "Interface language" },

        { Text::modeFreehand,          "Main levée",                  "Freehand" },
        { Text::modeFreehandTooltip,   "Dessiner librement la courbe", "Draw the curve freely" },
        { Text::modePoints,            "Points",                      "Points" },
        { Text::modePointsTooltip,     "Clic : ajouter un point. Glisser : déplacer. Clic droit ou double-clic : supprimer.",
                                       "Click: add a point. Drag: move it. Right-click or double-click: delete it." },

        { Text::presets,               "Presets",                     "Presets" },
        { Text::presetsTooltip,        "Waveforms intégrées",         "Built-in waveforms" },
        { Text::open,                  "Ouvrir…",                     "Open…" },
        { Text::openTooltip,           "Charger une waveform depuis un fichier .wavesketch",
                                       "Load a waveform from a .wavesketch file" },
        { Text::save,                  "Enregistrer…",                "Save…" },
        { Text::saveTooltip,           "Enregistrer la waveform dans un fichier .wavesketch",
                                       "Save the waveform to a .wavesketch file" },
        { Text::undo,                  "Annuler",                     "Undo" },
        { Text::undoTooltip,           "Annuler (Ctrl+Z)",            "Undo (Ctrl+Z)" },
        { Text::undoTooltipWithAction, "Annuler : {name} (Ctrl+Z)",   "Undo: {name} (Ctrl+Z)" },
        { Text::redo,                  "Rétablir",                    "Redo" },
        { Text::redoTooltip,           "Rétablir (Ctrl+Y)",           "Redo (Ctrl+Y)" },
        { Text::redoTooltipWithAction, "Rétablir : {name} (Ctrl+Y)",  "Redo: {name} (Ctrl+Y)" },

        { Text::shapeSine,             "Sinus",                       "Sine" },
        { Text::shapeTriangle,         "Triangle",                    "Triangle" },
        { Text::shapeSaw,              "Dents de scie",               "Saw" },
        { Text::shapeSquare,           "Carré",                       "Square" },
        { Text::shapeTooltip,          "Remplace le dessin par cette forme", "Replaces the drawing with this shape" },
        { Text::smooth,                "Lisser",                      "Smooth" },
        { Text::smoothTooltip,         "Adoucit la courbe (cliquer plusieurs fois pour lisser davantage)",
                                       "Softens the curve (click several times to smooth it further)" },
        { Text::invert,                "Inverser",                    "Invert" },
        { Text::invertTooltip,         "Inversion de phase : retourne la courbe verticalement",
                                       "Phase inversion: flips the curve upside down" },
        { Text::reset,                 "Réinitialiser",               "Reset" },
        { Text::resetTooltip,          "Revient au sinus de départ",  "Goes back to the initial sine wave" },
        { Text::bendTooltip,           "Amplitude de la molette de pitch bend, en demi-tons",
                                       "Pitch bend wheel range, in semitones" },

        { Text::panelEnvelope,         "ENVELOPPE",                   "ENVELOPE" },
        { Text::panelOutput,           "SORTIE",                      "OUTPUT" },
        { Text::hintFreehand,          "Main levée · cliquer-glisser pour dessiner une période",
                                       "Freehand · click and drag to draw one period" },
        { Text::hintPoints,            "Points · clic : ajouter · glisser : déplacer · clic droit / double-clic : supprimer",
                                       "Points · click: add · drag: move · right-click / double-click: delete" },

        { Text::actionShape,           "Forme {name}",                "Shape: {name}" },
        { Text::actionPreset,          "Preset {name}",               "Preset: {name}" },
        { Text::actionOpenFile,        "Ouvrir {name}",               "Open {name}" },
        { Text::actionPointsMode,      "Mode points",                 "Points mode" },
        { Text::actionFreehandMode,    "Mode main levée",             "Freehand mode" },
        { Text::actionDraw,            "Dessin",                      "Drawing" },
        { Text::actionAddPoint,        "Ajouter un point",            "Add a point" },
        { Text::actionMovePoint,       "Déplacer un point",           "Move a point" },
        { Text::actionDeletePoint,     "Supprimer un point",          "Delete a point" },

        { Text::dialogOpenTitle,       "Ouvrir une waveform",         "Open a waveform" },
        { Text::dialogSaveTitle,       "Enregistrer la waveform",     "Save the waveform" },
        { Text::errorNotXml,           "Ce fichier n'est pas un fichier XML lisible.",
                                       "This file is not a readable XML file." },
        { Text::errorInvalidWaveform,  "Ce fichier ne contient pas de waveform WaveSketch valide.",
                                       "This file does not contain a valid WaveSketch waveform." },
        { Text::errorCannotWrite,      "Impossible d'écrire le fichier {file}",
                                       "Could not write the file {file}" },
    };

    // Table indexée par Text, construite une fois (et vérifiée par les tests : aucun texte manquant).
    const std::array<const Entry*, static_cast<size_t> (Text::count)>& table()
    {
        static const auto t = []
        {
            std::array<const Entry*, static_cast<size_t> (Text::count)> result {};
            for (const auto& e : entries)
                result[static_cast<size_t> (e.id)] = &e;
            return result;
        }();
        return t;
    }

    const juce::Identifier languageKey { "language" };
}

juce::String translate (Text text, Language language)
{
    const auto index = static_cast<size_t> (text);
    if (index >= table().size() || table()[index] == nullptr)
        return {};

    const auto* entry = table()[index];
    return juce::String::fromUTF8 (language == Language::french ? entry->french : entry->english);
}

Language getSystemLanguage()
{
    return juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("fr") ? Language::french : Language::english;
}

//==============================================================================
LanguageSettings::LanguageSettings()
{
    juce::PropertiesFile::Options options;
    options.applicationName = "WaveSketch";
    options.filenameSuffix = ".settings";
    options.folderName = "WaveSketch";
    options.osxLibrarySubFolder = "Application Support";
    settings = std::make_unique<juce::PropertiesFile> (options);
    load();
}

LanguageSettings::LanguageSettings (const juce::File& settingsFile)
{
    settings = std::make_unique<juce::PropertiesFile> (settingsFile, juce::PropertiesFile::Options());
    load();
}

void LanguageSettings::load()
{
    const auto saved = settings->getValue (languageKey.toString());

    if (saved == "fr")      language = Language::french;
    else if (saved == "en") language = Language::english;
    else                    language = getSystemLanguage();
}

void LanguageSettings::setLanguage (Language newLanguage, bool persist)
{
    if (persist)
    {
        settings->setValue (languageKey.toString(), newLanguage == Language::french ? "fr" : "en");
        settings->saveIfNeeded();
    }

    if (newLanguage != language)
    {
        language = newLanguage;
        sendChangeMessage();
    }
}

} // namespace wavesketch::i18n
