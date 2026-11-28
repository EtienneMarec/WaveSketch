#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include "i18n/Strings.h"
#include "ui/Theme.h"

namespace wavesketch
{

// Préférences d'affichage (langue et thème), communes à toutes les instances du plugin et
// mémorisées d'une session à l'autre dans %APPDATA%\WaveSketch\WaveSketch.settings.
// À utiliser via juce::SharedResourcePointer<UiSettings>, depuis le message thread.
// Prévient ses écouteurs (ChangeListener) à chaque changement.
class UiSettings final : public juce::ChangeBroadcaster
{
public:
    UiSettings();                                  // fichier de réglages standard
    explicit UiSettings (const juce::File& settingsFile); // fichier précis (tests)

    i18n::Language getLanguage() const noexcept { return language; }
    theme::ThemeId getTheme() const noexcept    { return themeId; }

    // persist = false : change le réglage sans l'écrire sur le disque (captures d'écran, tests).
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
