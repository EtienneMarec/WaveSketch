#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "i18n/Strings.h"

using namespace wavesketch;
using namespace wavesketch::i18n;

class LanguageTests final : public juce::UnitTest
{
public:
    LanguageTests() : juce::UnitTest ("Langues (FR / EN)", "WaveSketch") {}

    void runTest() override
    {
        beginTest ("Chaque texte existe en francais et en anglais");
        for (int i = 0; i < static_cast<int> (Text::count); ++i)
        {
            const auto fr = translate (static_cast<Text> (i), Language::french);
            const auto en = translate (static_cast<Text> (i), Language::english);
            expect (fr.isNotEmpty(), "texte francais manquant : " + juce::String (i));
            expect (en.isNotEmpty(), "texte anglais manquant : " + juce::String (i));
        }

        beginTest ("Traductions distinctes et parametres {name} conserves");
        expectEquals (translate (Text::undo, Language::french), juce::String ("Annuler"));
        expectEquals (translate (Text::undo, Language::english), juce::String ("Undo"));
        for (auto t : { Text::undoTooltipWithAction, Text::redoTooltipWithAction, Text::actionShape,
                        Text::actionPreset, Text::actionOpenFile })
            for (auto lang : { Language::french, Language::english })
                expect (translate (t, lang).contains ("{name}"));
        for (auto lang : { Language::french, Language::english })
            expect (translate (Text::errorCannotWrite, lang).contains ("{file}"));

        beginTest ("Le choix de langue est memorise");
        {
            const auto file = juce::File::createTempFile (".settings");
            {
                LanguageSettings settings (file);
                settings.setLanguage (Language::french);
                settings.setLanguage (Language::english);
            }
            {
                LanguageSettings reloaded (file);
                expect (reloaded.getLanguage() == Language::english);
                reloaded.setLanguage (Language::french);
            }
            {
                LanguageSettings reloaded (file);
                expect (reloaded.getLanguage() == Language::french);
                reloaded.setLanguage (Language::english, false); // non enregistré
            }
            LanguageSettings reloaded (file);
            expect (reloaded.getLanguage() == Language::french);
            file.deleteFile();
        }

        beginTest ("L'interface s'ouvre dans les deux langues");
        {
            juce::SharedResourcePointer<LanguageSettings> shared;
            const auto previous = shared->getLanguage();

            for (auto lang : { Language::french, Language::english })
            {
                shared->setLanguage (lang, false);
                WaveSketchProcessor processor;
                std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
                expect (editor != nullptr);

                // Le bouton "Annuler" / "Undo" porte bien le texte de la langue choisie.
                bool found = false;
                for (auto* child : editor->getChildren())
                    if (auto* button = dynamic_cast<juce::TextButton*> (child))
                        found = found || button->getButtonText() == translate (Text::undo, lang);
                expect (found);
            }

            shared->setLanguage (previous, false);
        }
    }
};

static LanguageTests languageTests;
