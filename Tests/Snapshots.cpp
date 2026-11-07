#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "i18n/Strings.h"
#include "model/Presets.h"

// Rendu de l'interface dans des fichiers PNG, à plusieurs tailles, échelles d'affichage
// (100 %, 125 %, 150 %) et langues, pour vérifier la mise en page sans ouvrir de DAW.
// Utilisation : WaveSketchTests.exe --snapshots <dossier>
int renderSnapshots (const juce::File& folder)
{
    using wavesketch::i18n::Language;
    folder.createDirectory();

    struct Case { const char* name; int width, height; float scale; bool pointsMode; Language language; };
    const Case cases[] = {
        { "defaut_100_fr",   980,  660, 1.0f,  false, Language::french  },
        { "defaut_100_en",   980,  660, 1.0f,  false, Language::english },
        { "defaut_125_en",   980,  660, 1.25f, false, Language::english },
        { "defaut_150_fr",   980,  660, 1.5f,  true,  Language::french  },
        { "minimum_100_fr",  820,  560, 1.0f,  true,  Language::french  },
        { "minimum_100_en",  820,  560, 1.0f,  true,  Language::english },
        { "minimum_150_en",  820,  560, 1.5f,  false, Language::english },
        { "grand_100_en",   1600, 1000, 1.0f,  true,  Language::english },
    };

    juce::SharedResourcePointer<wavesketch::i18n::LanguageSettings> languageSettings;
    const auto previousLanguage = languageSettings->getLanguage();
    int written = 0;

    for (const auto& c : cases)
    {
        languageSettings->setLanguage (c.language, false); // ne modifie pas le réglage de l'utilisateur
        WaveSketchProcessor processor;

        for (const auto& preset : wavesketch::getBuiltInPresets())
            if (preset.getName (Language::english) == (c.pointsMode ? "Wave (points)" : "Organ"))
                processor.setWaveformState (preset.state);

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        editor->setSize (c.width, c.height);

        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, c.scale);
        const auto file = folder.getChildFile (juce::String (c.name) + ".png");
        file.deleteFile();

        juce::FileOutputStream stream (file);
        if (stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream))
            ++written;

        editor.reset();
    }

    languageSettings->setLanguage (previousLanguage, false);
    std::cout << written << " captures ecrites dans " << folder.getFullPathName() << "\n";
    return written == (int) std::size (cases) ? 0 : 1;
}
