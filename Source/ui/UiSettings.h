#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include "i18n/Strings.h"
#include "ui/Theme.h"

namespace wavesketch
{

// Display preferences (language and theme), shared by every instance of the plugin and
// remembered from one session to the next in %APPDATA%\WaveSketch\WaveSketch.settings.
// To be used through juce::SharedResourcePointer<UiSettings>, from the message thread.
// Notifies its listeners (ChangeListener) on every change.
class UiSettings final : public juce::ChangeBroadcaster
{
public:
    UiSettings();                                  // standard settings file
    explicit UiSettings (const juce::File& settingsFile); // specific file (tests)

    i18n::Language getLanguage() const noexcept { return language; }
    theme::ThemeId getTheme() const noexcept    { return themeId; }

    // persist = false: changes the setting without writing it to disk (screenshots, tests).
    void setLanguage (i18n::Language newLanguage, bool persist = true);
    void setTheme (theme::ThemeId newTheme, bool persist = true);

    juce::String tr (i18n::Text text) const { return i18n::translate (text, language); }

private:
    void load();
    void save (const juce::String& key, const juce::String& value);

    std::unique_ptr<juce::PropertiesFile> settings;
    i18n::Language language = i18n::Language::english;
    theme::ThemeId themeId = theme::ThemeId::paper;

    JUCE_DECLARE_NON_COPYABLE (UiSettings)
};

} // namespace wavesketch
