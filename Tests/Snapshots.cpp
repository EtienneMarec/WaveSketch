#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "model/Presets.h"
#include "ui/UiSettings.h"

// Rendu de l'interface dans des fichiers PNG, à plusieurs tailles, échelles d'affichage
// (100 %, 125 %, 150 %), langues et thèmes, pour vérifier la mise en page sans ouvrir de DAW.
// Utilisation : WaveSketchTests.exe --snapshots <dossier>
int renderSnapshots (const juce::File& folder)
{
    using wavesketch::i18n::Language;
    using wavesketch::theme::ThemeId;
    folder.createDirectory();

    struct Case { const char* name; int width, height; float scale; bool pointsMode; Language language; ThemeId theme; bool borderless = false; };
    const Case cases[] = {
        { "papier_defaut_100_fr",  1080, 957, 1.0f,  false, Language::french,  ThemeId::paper },
        { "papier_defaut_100_en",  1080, 957, 1.0f,  true,  Language::english, ThemeId::paper },
        { "papier_defaut_150_fr",  1080, 957, 1.5f,  true,  Language::french,  ThemeId::paper },
        { "papier_minimum_100_fr", 900,  798, 1.0f,  false, Language::french,  ThemeId::paper },
        { "papier_minimum_125_en", 900,  798, 1.25f, true,  Language::english, ThemeId::paper },
        { "papier_grand_100_fr",  1600, 1418, 1.0f,  true,  Language::french,  ThemeId::paper },
        { "sombre_defaut_100_fr",  1080, 957, 1.0f,  false, Language::french,  ThemeId::dark  },
        { "sombre_minimum_150_en", 900,  798, 1.5f,  true,  Language::english, ThemeId::dark  },
        // Version autonome, fenêtre sans bord : l'extérieur de la feuille est transparent.
        { "autonome_papier_100_fr", 1080, 957, 1.0f, false, Language::french,  ThemeId::paper, true },
        { "autonome_sombre_100_en", 1080, 957, 1.0f, true,  Language::english, ThemeId::dark,  true },
    };

    juce::SharedResourcePointer<wavesketch::UiSettings> settings;
    const auto previousLanguage = settings->getLanguage();
    const auto previousTheme = settings->getTheme();
    int written = 0;

    for (const auto& c : cases)
    {
        // Ne modifie pas les réglages enregistrés de l'utilisateur.
        settings->setLanguage (c.language, false);
        settings->setTheme (c.theme, false);
        WaveSketchProcessor processor;

        for (const auto& preset : wavesketch::getBuiltInPresets())
            if (preset.getName (Language::english) == (c.pointsMode ? "Wave (points)" : "Organ"))
                processor.setWaveformState (preset.state);

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        if (c.borderless)
            if (auto* sheetEditor = dynamic_cast<WaveSketchEditor*> (editor.get()))
                sheetEditor->enableBorderlessWindow ({});

        editor->setSize (c.width, c.height);

        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, c.scale);
        const auto file = folder.getChildFile (juce::String (c.name) + ".png");
        file.deleteFile();

        juce::FileOutputStream stream (file);
        if (stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream))
            ++written;

        editor.reset();
    }

    settings->setLanguage (previousLanguage, false);
    settings->setTheme (previousTheme, false);
    std::cout << written << " captures ecrites dans " << folder.getFullPathName() << "\n";
    return written == (int) std::size (cases) ? 0 : 1;
}
