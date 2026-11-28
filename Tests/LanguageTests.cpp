#include <juce_gui_basics/juce_gui_basics.h>

#include "PluginProcessor.h"
#include "i18n/Strings.h"
#include "ui/UiResources.h"
#include "ui/UiSettings.h"

using namespace wavesketch;
using namespace wavesketch::i18n;

class LanguageTests final : public juce::UnitTest
{
public:
    LanguageTests() : juce::UnitTest ("Langues (FR / EN) et themes", "WaveSketch") {}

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

        beginTest ("Langue et theme memorises ; theme papier par defaut");
        {
            const auto file = juce::File::createTempFile (".settings");
            {
                UiSettings settings (file);
                expect (settings.getTheme() == theme::ThemeId::paper); // thème principal
                settings.setLanguage (Language::french);
                settings.setLanguage (Language::english);
                settings.setTheme (theme::ThemeId::dark);
            }
            {
                UiSettings reloaded (file);
                expect (reloaded.getLanguage() == Language::english);
                expect (reloaded.getTheme() == theme::ThemeId::dark);
                reloaded.setLanguage (Language::french);
                reloaded.setTheme (theme::ThemeId::paper);
            }
            {
                UiSettings reloaded (file);
                expect (reloaded.getLanguage() == Language::french);
                expect (reloaded.getTheme() == theme::ThemeId::paper);
                reloaded.setLanguage (Language::english, false); // non enregistrés
                reloaded.setTheme (theme::ThemeId::dark, false);
            }
            UiSettings reloaded (file);
            expect (reloaded.getLanguage() == Language::french);
            expect (reloaded.getTheme() == theme::ThemeId::paper);
            file.deleteFile();
        }

        beginTest ("Police manuscrite en deux fichiers : lettres dans la 1re, chiffres et symboles dans la 2de");
        {
            juce::SharedResourcePointer<UiResources> resources;
            expect (resources->handTypeface != nullptr);
            expect (resources->handSymbolsTypeface != nullptr);

            const auto font = theme::handFont (20.0f);
            const auto familyFor = [&font] (const juce::String& text)
            {
                return font.findSuitableFontForText (text).getTypefacePtr()->getName();
            };

            expectEquals (familyFor ("Sinus"), resources->handTypeface->getName());
            for (const auto& text : juce::StringArray { "0123456789", juce::String::fromUTF8 ("…"), "(+/-%)",
                                                        juce::String::fromUTF8 ("±·û") })
                expectEquals (familyFor (text), juce::String (UiResources::handSymbolsFamily), text);
        }

        beginTest ("L'interface s'ouvre dans les deux langues et les deux themes");
        {
            juce::SharedResourcePointer<UiSettings> shared;
            const auto previousLanguage = shared->getLanguage();
            const auto previousTheme = shared->getTheme();

            for (auto themeId : { theme::ThemeId::paper, theme::ThemeId::dark })
                for (auto lang : { Language::french, Language::english })
                {
                    shared->setLanguage (lang, false);
                    shared->setTheme (themeId, false);
                    WaveSketchProcessor processor;
                    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
                    expect (editor != nullptr);

                    // Le bouton "Annuler" / "Undo" porte bien le texte de la langue choisie.
                    bool found = false;
                    for (auto* child : editor->getChildren())
                        if (auto* button = dynamic_cast<juce::TextButton*> (child))
                            found = found || button->getButtonText() == translate (Text::undo, lang);
                    expect (found);

                    expect (theme::paletteOf (*editor).id == themeId);

                    // Rendu complet de la fenêtre (vérifie qu'aucun tracé ne plante).
                    const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
                    expect (image.isValid());
                }

            shared->setLanguage (previousLanguage, false);
            shared->setTheme (previousTheme, false);
        }
    }
};

static LanguageTests languageTests;
