// Standalone app (WaveSketch.exe): replaces the one provided by JUCE to show the plugin
// in a borderless window, where only the sheet of paper appears on screen.
//
// JUCE's audio engine (StandalonePluginHolder) is kept as it is: choice of sound card
// and MIDI keyboard, automatic saving of the state between two launches.
// This file is only used by the standalone app (JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1).

#include "PluginEditor.h"

// Modules required by the JUCE header below, to be included before it (same order as
// JUCE's original standalone app).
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

// Window without title bar or border, transparent: only what the editor draws is visible.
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
        editor->addMouseListener (this, false); // clicks on the paper itself: moving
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
        editor = nullptr; // the editor must go before the processor (owned by holder)
    }

    // Alt+F4 or closing from the taskbar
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
    // The editor changes size (resize corner): the window follows.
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

            // Only restore the position if the sheet stays properly visible on a screen.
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
        // Same settings as JUCE's standalone app: the saved state is kept.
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
            juce::Array<juce::StandalonePluginHolder::PluginInOuts>(), true /* open MIDI keyboards */);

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
        // First close any open dialog box (audio settings, file...).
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

// Entry point of the standalone app, called by JUCE.
juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication()
{
    return new wavesketch::StandaloneApp();
}
