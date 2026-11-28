#pragma once

#include "PluginProcessor.h"
#include "dsp/WaveShapes.h"
#include "ui/IconButton.h"
#include "ui/SketchKeyboard.h"
#include "ui/Theme.h"
#include "ui/UiSettings.h"
#include "ui/WaveformEditor.h"

class WaveSketchEditor final : public juce::AudioProcessorEditor,
                               private juce::ChangeListener
{
public:
    explicit WaveSketchEditor (WaveSketchProcessor&);
    ~WaveSketchEditor() override;

    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    bool hitTest (int x, int y) override;

    // Version autonome : fenêtre sans bord où seule la feuille apparaît. L'extérieur de la feuille
    // devient transparent, et la feuille porte ses propres boutons (réglages, réduire, fermer)
    // ainsi qu'un coin pour la redimensionner. Appelé par l'application autonome (StandaloneApp.cpp).
    struct WindowControls
    {
        std::function<void()> showAudioSettings, minimise, close;
    };

    void enableBorderlessWindow (WindowControls);
    bool isBorderlessWindow() const noexcept { return borderless; }

    // La fenêtre a exactement les proportions de la feuille du croquis (largeur / hauteur ≈ 1,128).
    static constexpr int kMinWidth = 900, kMinHeight = 798;
    static constexpr int kMaxWidth = 2200, kMaxHeight = 1950;
    static constexpr int kDefaultWidth = 1080, kDefaultHeight = 957;

private:
    // Un potentiomètre relié à un paramètre automatisable.
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void updateButtonStates();
    void applyLanguage(); // (ré)écrit tous les textes dans la langue choisie
    void applyTheme();    // applique le thème choisi (papier ou sombre)
    juce::String tr (wavesketch::i18n::Text text) const { return settings->tr (text); }

    void addKnob (Knob&, const juce::String& paramId, const juce::String& name);
    void addButton (juce::Button&, std::function<void()> onClick);
    void applyToWaveform (const juce::String& actionName,
                          const std::function<void (wavesketch::WaveformState&)>& operation);
    void toggleMode();
    void openWaveformFile();
    void saveWaveformFile();
    void showError (const juce::String& message);
    void layoutKnobGroup (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs);
    void paintPanel (juce::Graphics&, juce::Rectangle<int> panel, wavesketch::i18n::Text title) const;
    juce::Rectangle<int> getContentArea() const; // zone où se place l'interface (dans la feuille)

    WaveSketchProcessor& audioProcessor;
    juce::SharedResourcePointer<wavesketch::UiSettings> settings;
    wavesketch::theme::LookAndFeel lookAndFeel { settings->getTheme() };
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::TextButton frenchButton, englishButton;
    wavesketch::IconButton themeButton { "theme" };
    wavesketch::IconButton modeButton { "mode" }; // le crayon entouré du croquis
    juce::ComboBox presetBox;
    juce::TextButton openButton, saveButton, undoButton, redoButton;
    juce::TextButton sineButton, triangleButton, sawButton, squareButton;
    juce::TextButton smoothButton, invertButton, resetButton;
    WaveformEditor waveformEditor { audioProcessor };
    Knob attackKnob, decayKnob, sustainKnob, releaseKnob, gainKnob, bendKnob;
    wavesketch::SketchKeyboard keyboard;

    // Fenêtre sans bord (version autonome uniquement)
    bool borderless = false;
    WindowControls windowControls;
    wavesketch::IconButton settingsButton { "window-settings" };
    wavesketch::IconButton minimiseButton { "window-minimise" };
    wavesketch::IconButton closeButton { "window-close" };
    std::unique_ptr<juce::ResizableCornerComponent> sheetResizer;

    // Zones calculées dans resized() et décorées dans paint()
    juce::Rectangle<int> titleArea, waveformLabelArea, envelopePanel, outputPanel;
    juce::Path sheetPath; // contour de la feuille à la taille actuelle

    std::unique_ptr<juce::FileChooser> fileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveSketchEditor)
};
