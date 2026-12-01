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
    LanguageTests() : juce::UnitTest ("Languages (FR / EN) and themes", "WaveSketch") {}

    void runTest() override
    {
        beginTest ("Every text exists in French and in English");
        for (int i = 0; i < static_cast<int> (Text::count); ++i)
        {
            const auto fr = translate (static_cast<Text> (i), Language::french);
            const auto en = translate (static_cast<Text> (i), Language::english);
            expect (fr.isNotEmpty(), "missing French text: " + juce::String (i));
            expect (en.isNotEmpty(), "missing English text: " + juce::String (i));
        }

        beginTest ("Distinct translations and {name} parameters kept");
        expectEquals (translate (Text::undo, Language::french), juce::String ("Annuler"));
        expectEquals (translate (Text::undo, Language::english), juce::String ("Undo"));
        for (auto t : { Text::undoTooltipWithAction, Text::redoTooltipWithAction, Text::actionShape,
                        Text::actionPreset, Text::actionOpenFile })
            for (auto lang : { Language::french, Language::english })
                expect (translate (t, lang).contains ("{name}"));
        for (auto lang : { Language::french, Language::english })
            expect (translate (Text::errorCannotWrite, lang).contains ("{file}"));

        beginTest ("Language and theme remembered; paper theme by default");
        {
            const auto file = juce::File::createTempFile (".settings");
            {
                UiSettings settings (file);
                expect (settings.getTheme() == theme::ThemeId::paper); // main theme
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
                reloaded.setLanguage (Language::english, false); // not saved
                reloaded.setTheme (theme::ThemeId::dark, false);
            }
            UiSettings reloaded (file);
            expect (reloaded.getLanguage() == Language::french);
            expect (reloaded.getTheme() == theme::ThemeId::paper);
            file.deleteFile();
        }

        beginTest ("Handwritten font in two files: letters in the 1st, digits and symbols in the 2nd");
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

        beginTest ("The UI opens in both languages and both themes");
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

                    // The "Annuler" / "Undo" button does carry the text of the chosen language.
                    bool found = false;
                    for (auto* child : editor->getChildren())
                        if (auto* button = dynamic_cast<juce::TextButton*> (child))
                            found = found || button->getButtonText() == translate (Text::undo, lang);
                    expect (found);

                    expect (theme::paletteOf (*editor).id == themeId);

                    // Full render of the window (checks that no drawing code crashes).
                    const auto image = editor->createComponentSnapshot (editor->getLocalBounds());
                    expect (image.isValid());
                }

            shared->setLanguage (previousLanguage, false);
            shared->setTheme (previousTheme, false);
        }
    }
};

static LanguageTests languageTests;
