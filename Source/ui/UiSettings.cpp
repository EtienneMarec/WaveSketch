#include "UiSettings.h"

namespace wavesketch
{

namespace
{
    constexpr const char* languageKey = "language";
    constexpr const char* themeKey = "theme";
}

UiSettings::UiSettings()
{
    juce::PropertiesFile::Options options;
    options.applicationName = "WaveSketch";
    options.filenameSuffix = ".settings";
    options.folderName = "WaveSketch";
    options.osxLibrarySubFolder = "Application Support";
    settings = std::make_unique<juce::PropertiesFile> (options);
    load();
}

UiSettings::UiSettings (const juce::File& settingsFile)
{
    settings = std::make_unique<juce::PropertiesFile> (settingsFile, juce::PropertiesFile::Options());
    load();
}

void UiSettings::load()
{
    const auto savedLanguage = settings->getValue (languageKey);
    if (savedLanguage == "fr")      language = i18n::Language::french;
    else if (savedLanguage == "en") language = i18n::Language::english;
    else                            language = i18n::getSystemLanguage();

    // Le thème papier (dessiné) est le thème principal : c'est lui qu'on obtient par défaut.
    themeId = settings->getValue (themeKey) == "dark" ? theme::ThemeId::dark : theme::ThemeId::paper;
}

void UiSettings::save (const juce::String& key, const juce::String& value)
{
    settings->setValue (key, value);
    settings->saveIfNeeded();
}

void UiSettings::setLanguage (i18n::Language newLanguage, bool persist)
{
    if (persist)
        save (languageKey, newLanguage == i18n::Language::french ? "fr" : "en");

    if (newLanguage != language)
    {
        language = newLanguage;
        sendChangeMessage();
    }
}

void UiSettings::setTheme (theme::ThemeId newTheme, bool persist)
{
    if (persist)
        save (themeKey, newTheme == theme::ThemeId::dark ? "dark" : "paper");

    if (newTheme != themeId)
    {
        themeId = newTheme;
        sendChangeMessage();
    }
}

} // namespace wavesketch
