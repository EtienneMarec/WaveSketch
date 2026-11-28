// Application autonome (WaveSketch.exe) : remplace celle fournie par JUCE pour afficher le plugin
// dans une fenêtre sans bord, où seule la feuille de papier apparaît à l'écran.
//
// Le moteur audio de JUCE (StandalonePluginHolder) est conservé tel quel : choix de la carte son
// et du clavier MIDI, sauvegarde automatique de l'état entre deux lancements.
// Ce fichier n'est utilisé que par la version autonome (JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1).

#include "PluginEditor.h"

// Modules nécessaires à l'en-tête de JUCE ci-dessous, à inclure avant lui (même ordre que
// l'application autonome d'origine de JUCE).
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

namespace wavesketch
{

namespace
{
    constexpr const char* windowPositionKey = "sheetWindowPosition";
}

// Fenêtre sans barre de titre ni bord, transparente : on ne voit que ce que l'éditeur dessine.
class SheetWindow final : public juce::Component,
                          private juce::ComponentListener
{
public:
    SheetWindow (juce::StandalonePluginHolder& holderToUse, juce::PropertySet& settingsToUse)
        : holder (holderToUse), settings (settingsToUse)
    {
        setName (JucePlugin_Name);
        setOpaque (false);

        editor.reset (holder.processor->createEditorAndMakeActive());
        jassert (editor != nullptr);

        if (auto* sheetEditor = dynamic_cast<WaveSketchEditor*> (editor.get()))
        {
            sheetEditor->enableBorderlessWindow ({
                [this] { holder.showAudioSettingsDialog(); },
                [this] { if (auto* peer = getPeer()) peer->setMinimised (true); },
                [] { juce::JUCEApplication::getInstance()->systemRequestedQuit(); } });
        }

        addAndMakeVisible (*editor);
        editor->addComponentListener (this);
        editor->addMouseListener (this, false); // clics sur le papier lui-même : déplacement
        setSize (editor->getWidth(), editor->getHeight());
        restorePosition();

        addToDesktop (juce::ComponentPeer::windowAppearsOnTaskbar | juce::ComponentPeer::windowIsSemiTransparent);
        setVisible (true);
        editor->grabKeyboardFocus();
    }

    ~SheetWindow() override
    {
        savePosition();
        editor->removeMouseListener (this);
        editor->removeComponentListener (this);
        editor = nullptr; // l'éditeur doit disparaître avant le processeur (détenu par holder)
    }

    // Alt+F4 ou fermeture depuis la barre des tâches
    void userTriedToCloseWindow() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.eventComponent == editor.get())
            dragger.startDraggingComponent (this, e.getEventRelativeTo (this));
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.eventComponent == editor.get())
            dragger.dragComponent (this, e.getEventRelativeTo (this), nullptr);
    }

    void mouseUp (const juce::MouseEvent& e) override
    {
        if (e.eventComponent == editor.get())
            savePosition();
    }

private:
    // L'éditeur change de taille (coin de redimensionnement) : la fenêtre suit.
    void componentMovedOrResized (juce::Component& component, bool, bool wasResized) override
    {
        if (wasResized && &component == editor.get())
            setSize (editor->getWidth(), editor->getHeight());
    }

    void restorePosition()
    {
        const auto saved = juce::StringArray::fromTokens (settings.getValue (windowPositionKey), " ", "");

        if (saved.size() == 2)
        {
            const juce::Point<int> topLeft { saved[0].getIntValue(), saved[1].getIntValue() };

            // On ne restaure la position que si la feuille reste bien visible sur un écran.
            const auto bounds = getLocalBounds().withPosition (topLeft);
            for (const auto& display : juce::Desktop::getInstance().getDisplays().displays)
                if (const auto screen = display.userBounds.toNearestInt();
                    screen.getIntersection (bounds).getWidth() > 200 && screen.contains (bounds.getCentre()))
                {
                    setTopLeftPosition (topLeft);
                    return;
                }
        }

        centreWithSize (getWidth(), getHeight());
    }

    void savePosition()
    {
        settings.setValue (windowPositionKey, juce::String (getX()) + " " + juce::String (getY()));
    }

    juce::StandalonePluginHolder& holder;
    juce::PropertySet& settings;
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    juce::ComponentDragger dragger;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SheetWindow)
};

//==============================================================================
class StandaloneApp final : public juce::JUCEApplication
{
public:
    StandaloneApp()
    {
        // Mêmes réglages que l'application autonome de JUCE : l'état enregistré est conservé.
        juce::PropertiesFile::Options options;
        options.applicationName = juce::CharPointer_UTF8 (JucePlugin_Name);
        options.filenameSuffix = ".settings";
        options.osxLibrarySubFolder = "Application Support";
        options.folderName = "";
        appProperties.setStorageParameters (options);
    }

    const juce::String getApplicationName() override           { return juce::CharPointer_UTF8 (JucePlugin_Name); }
    const juce::String getApplicationVersion() override        { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override                 { return true; }
    void anotherInstanceStarted (const juce::String&) override {}

    void initialise (const juce::String&) override
    {
        pluginHolder = std::make_unique<juce::StandalonePluginHolder> (
            appProperties.getUserSettings(), false, juce::String(), nullptr,
            juce::Array<juce::StandalonePluginHolder::PluginInOuts>(), true /* ouvrir les claviers MIDI */);

        if (! juce::Desktop::getInstance().getDisplays().displays.isEmpty())
            window = std::make_unique<SheetWindow> (*pluginHolder, *appProperties.getUserSettings());
    }

    void shutdown() override
    {
        if (pluginHolder != nullptr)
            pluginHolder->savePluginState();

        window = nullptr;
        pluginHolder = nullptr;
        appProperties.saveIfNeeded();
    }

    void systemRequestedQuit() override
    {
        // Ferme d'abord une éventuelle boîte de dialogue ouverte (réglages audio, fichier...).
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents())
        {
            juce::Timer::callAfterDelay (100, []
            {
                if (auto* app = juce::JUCEApplicationBase::getInstance())
                    app->systemRequestedQuit();
            });
            return;
        }

        quit();
    }

private:
    juce::ApplicationProperties appProperties;
    std::unique_ptr<juce::StandalonePluginHolder> pluginHolder;
    std::unique_ptr<SheetWindow> window;
};

} // namespace wavesketch

// Point d'entrée de l'application autonome, appelé par JUCE.
juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication()
{
    return new wavesketch::StandaloneApp();
}
