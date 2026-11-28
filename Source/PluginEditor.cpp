#include "PluginEditor.h"
#include "Parameters.h"
#include "dsp/WaveformOps.h"
#include "model/Presets.h"
#include "ui/PaperOutline.h"
#include "ui/Sketch.h"

using namespace wavesketch;
using i18n::Text;

namespace
{
    constexpr int kLanguageGroup = 1002;

    // Dossier proposé par les boîtes de dialogue : le dernier utilisé, sinon Documents\WaveSketch.
    juce::File& lastWaveformFolder()
    {
        static juce::File folder;
        return folder;
    }

    juce::File getWaveformFolder()
    {
        auto& folder = lastWaveformFolder();
        if (! folder.isDirectory())
            folder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("WaveSketch");
        return folder;
    }

    void rememberWaveformFolder (const juce::File& file)
    {
        lastWaveformFolder() = file.getParentDirectory();
    }

    // Place une rangée de boutons collés les uns aux autres (bords communs sans arrondi).
    void layoutButtonRow (juce::Rectangle<int>& row, std::initializer_list<juce::Button*> buttons, int width, bool fromLeft)
    {
        const int count = static_cast<int> (buttons.size());
        int index = 0;

        for (auto* b : buttons)
        {
            int edges = 0;
            if (index > 0)         edges |= juce::Button::ConnectedOnLeft;
            if (index < count - 1) edges |= juce::Button::ConnectedOnRight;
            b->setConnectedEdges (edges);
            ++index;
        }

        if (fromLeft)
        {
            for (auto* b : buttons)
                b->setBounds (row.removeFromLeft (width));
        }
        else
        {
            for (auto it = std::rbegin (buttons); it != std::rend (buttons); ++it)
                (*it)->setBounds (row.removeFromRight (width));
        }
    }
}

WaveSketchEditor::WaveSketchEditor (WaveSketchProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      keyboard (p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lookAndFeel);

    // --- Langue (FR / EN) et thème ---
    for (auto* b : { &frenchButton, &englishButton })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (kLanguageGroup);
    }
    frenchButton.setButtonText ("FR");
    englishButton.setButtonText ("EN");
    addButton (frenchButton, [this] { settings->setLanguage (i18n::Language::french); });
    addButton (englishButton, [this] { settings->setLanguage (i18n::Language::english); });
    addButton (themeButton, [this]
    {
        settings->setTheme (settings->getTheme() == theme::ThemeId::paper ? theme::ThemeId::dark : theme::ThemeId::paper);
    });

    // --- Mode d'édition : le crayon entouré, en haut à droite comme sur le croquis ---
    addButton (modeButton, [this] { toggleMode(); });

    // --- Presets et fichiers ---
    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedId() - 1;
        const auto& list = getBuiltInPresets();
        if (index >= 0 && index < static_cast<int> (list.size()))
        {
            const auto& preset = list[static_cast<size_t> (index)];
            audioProcessor.applyWaveformChange (preset.state,
                                                tr (Text::actionPreset).replace ("{name}", preset.getName (settings->getLanguage())));
        }
        presetBox.setSelectedId (0, juce::dontSendNotification);
    };
    addAndMakeVisible (presetBox);

    addButton (openButton, [this] { openWaveformFile(); });
    addButton (saveButton, [this] { saveWaveformFile(); });
    addButton (undoButton, [this] { audioProcessor.getUndoManager().undo(); });
    addButton (redoButton, [this] { audioProcessor.getUndoManager().redo(); });

    // --- Formes de base et outils ---
    const auto addShape = [this] (juce::TextButton& button, Text name, BasicShape shape)
    {
        addButton (button, [this, shape, name]
        {
            audioProcessor.applyWaveformChange (WaveformState::fromSamples (makeBasicShape (shape)),
                                                tr (Text::actionShape).replace ("{name}", tr (name)));
        });
    };
    addShape (sineButton,     Text::shapeSine,     BasicShape::sine);
    addShape (triangleButton, Text::shapeTriangle, BasicShape::triangle);
    addShape (sawButton,      Text::shapeSaw,      BasicShape::saw);
    addShape (squareButton,   Text::shapeSquare,   BasicShape::square);

    addButton (smoothButton, [this] { applyToWaveform (tr (Text::smooth), [] (WaveformState& s) { ops::smooth (s.samples); }); });

    addButton (invertButton, [this]
    {
        applyToWaveform (tr (Text::invert), [] (WaveformState& s)
        {
            if (s.mode == EditMode::points)
            {
                auto points = s.points;
                for (auto& pt : points)
                    pt.y = -pt.y;
                s = WaveformState::fromPoints (std::move (points));
            }
            else
            {
                ops::invert (s.samples);
            }
        });
    });

    addButton (resetButton, [this]
    {
        audioProcessor.applyWaveformChange (WaveformState::fromSamples (makeBasicShape (BasicShape::sine)), tr (Text::reset));
    });

    addAndMakeVisible (waveformEditor);

    // --- Réglages (noms identiques en français et en anglais) ---
    addKnob (attackKnob,  params::attack,    "Attack");
    addKnob (decayKnob,   params::decay,     "Decay");
    addKnob (sustainKnob, params::sustain,   "Sustain");
    addKnob (releaseKnob, params::release,   "Release");
    addKnob (gainKnob,    params::gain,      "Volume");
    addKnob (bendKnob,    params::bendRange, "Bend");

    keyboard.setAvailableRange (24, 108);
    keyboard.setLowestVisibleKey (48);
    keyboard.setScrollButtonWidth (20);
    addAndMakeVisible (keyboard);

    audioProcessor.addChangeListener (this);
    audioProcessor.getUndoManager().addChangeListener (this);
    settings->addChangeListener (this);
    applyLanguage();

    // À lire avant setResizeLimits(), qui redimensionne déjà la fenêtre (et donc écrase la taille mémorisée).
    const auto saved = audioProcessor.getSavedEditorSize();

    setWantsKeyboardFocus (true);
    setResizable (true, true);
    setResizeLimits (kMinWidth, kMinHeight, kMaxWidth, kMaxHeight);
    getConstrainer()->setFixedAspectRatio (sheet::kSheetAspectRatio); // la feuille ne se déforme jamais

    // La hauteur se déduit de la largeur, pour garder les proportions de la feuille.
    const int width = saved.x >= kMinWidth ? juce::jmin (saved.x, kMaxWidth) : kDefaultWidth;
    setSize (width, juce::roundToInt (static_cast<float> (width) / sheet::kSheetAspectRatio));

    applyTheme();
}

WaveSketchEditor::~WaveSketchEditor()
{
    settings->removeChangeListener (this);
    audioProcessor.getUndoManager().removeChangeListener (this);
    audioProcessor.removeChangeListener (this);

    // Évite une note bloquée si la fenêtre se ferme pendant qu'une touche est enfoncée.
    audioProcessor.getKeyboardState().allNotesOff (1);
    setLookAndFeel (nullptr);
}

//==============================================================================
void WaveSketchEditor::addKnob (Knob& knob, const juce::String& paramId, const juce::String& name)
{
    knob.slider.setName (paramId); // chaque potentiomètre a ainsi son propre tracé « à la main »
    knob.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 96, 22);
    knob.slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
    knob.slider.setDoubleClickReturnValue (true, audioProcessor.getParameters().getParameter (paramId)->convertFrom0to1 (
                                                     audioProcessor.getParameters().getParameter (paramId)->getDefaultValue()));
    addAndMakeVisible (knob.slider);

    knob.label.setText (name, juce::dontSendNotification);
    knob.label.setJustificationType (juce::Justification::centred);
    knob.label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (knob.label);

    knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.getParameters(), paramId, knob.slider);
}

void WaveSketchEditor::addButton (juce::Button& button, std::function<void()> onClick)
{
    button.onClick = std::move (onClick);
    addAndMakeVisible (button);
}

void WaveSketchEditor::applyLanguage()
{
    const auto lang = settings->getLanguage();
    frenchButton.setToggleState (lang == i18n::Language::french, juce::dontSendNotification);
    englishButton.setToggleState (lang == i18n::Language::english, juce::dontSendNotification);
    frenchButton.setTooltip (tr (Text::languageTooltip));
    englishButton.setTooltip (tr (Text::languageTooltip));

    const auto setText = [this] (juce::Button& b, Text label, Text tooltip)
    {
        b.setButtonText (tr (label));
        b.setTooltip (tr (tooltip));
    };

    setText (openButton,     Text::open,          Text::openTooltip);
    setText (saveButton,     Text::save,          Text::saveTooltip);
    setText (undoButton,     Text::undo,          Text::undoTooltip);
    setText (redoButton,     Text::redo,          Text::redoTooltip);
    setText (sineButton,     Text::shapeSine,     Text::shapeTooltip);
    setText (triangleButton, Text::shapeTriangle, Text::shapeTooltip);
    setText (sawButton,      Text::shapeSaw,      Text::shapeTooltip);
    setText (squareButton,   Text::shapeSquare,   Text::shapeTooltip);
    setText (smoothButton,   Text::smooth,        Text::smoothTooltip);
    setText (invertButton,   Text::invert,        Text::invertTooltip);
    setText (resetButton,    Text::reset,         Text::resetTooltip);
    bendKnob.slider.setTooltip (tr (Text::bendTooltip));
    settingsButton.setTooltip (tr (Text::windowSettings));
    minimiseButton.setTooltip (tr (Text::windowMinimise));
    closeButton.setTooltip (tr (Text::windowClose));
    themeButton.setTooltip (tr (settings->getTheme() == theme::ThemeId::paper ? Text::themeTooltipToDark : Text::themeTooltipToPaper));

    presetBox.clear (juce::dontSendNotification);
    presetBox.setTextWhenNothingSelected (tr (Text::presets));
    presetBox.setTooltip (tr (Text::presetsTooltip));
    const auto& presets = getBuiltInPresets();
    for (int i = 0; i < static_cast<int> (presets.size()); ++i)
        presetBox.addItem (presets[static_cast<size_t> (i)].getName (lang), i + 1);

    updateButtonStates();
    waveformEditor.repaint();
    repaint();
}

void WaveSketchEditor::applyTheme()
{
    const auto themeId = settings->getTheme();
    lookAndFeel.setTheme (themeId);
    const auto& p = lookAndFeel.getPalette();

    themeButton.setIcon (themeId == theme::ThemeId::paper ? IconButton::Icon::moon : IconButton::Icon::paper);
    themeButton.setTooltip (tr (themeId == theme::ThemeId::paper ? Text::themeTooltipToDark : Text::themeTooltipToPaper));

    for (auto* k : { &attackKnob, &decayKnob, &sustainKnob, &releaseKnob, &gainKnob, &bendKnob })
    {
        k->label.setFont (theme::titleFont (p, 16.0f, true));
        k->label.setColour (juce::Label::textColourId, p.text);
    }

    // Les couleurs des éléments déjà créés (zones de valeur des potentiomètres...) sont recalculées,
    // et la mise en page refaite (en thème papier, l'interface se place à l'intérieur de la feuille).
    sendLookAndFeelChange();
    resized();
    repaint();
}

void WaveSketchEditor::changeListenerCallback (juce::ChangeBroadcaster* source)
{
    if (source == &settings.get())
    {
        if (lookAndFeel.getPalette().id != settings->getTheme())
            applyTheme();

        applyLanguage();
    }
    else
    {
        updateButtonStates();
    }
}

void WaveSketchEditor::applyToWaveform (const juce::String& actionName,
                                        const std::function<void (WaveformState&)>& operation)
{
    auto state = audioProcessor.getWaveformState();
    operation (state);
    audioProcessor.applyWaveformChange (state, actionName);
}

void WaveSketchEditor::toggleMode()
{
    const auto state = audioProcessor.getWaveformState();
    const auto newMode = state.mode == EditMode::points ? EditMode::freehand : EditMode::points;
    audioProcessor.applyWaveformChange (state.withMode (newMode),
                                        tr (newMode == EditMode::points ? Text::actionPointsMode : Text::actionFreehandMode));
}

void WaveSketchEditor::updateButtonStates()
{
    const bool pointsMode = audioProcessor.getWaveformState().mode == EditMode::points;
    modeButton.setIcon (pointsMode ? IconButton::Icon::points : IconButton::Icon::pencil);
    modeButton.setTooltip (tr (pointsMode ? Text::modeSwitchToFreehand : Text::modeSwitchToPoints));
    smoothButton.setEnabled (! pointsMode); // en mode points, la courbe est déjà lisse

    auto& undo = audioProcessor.getUndoManager();
    undoButton.setEnabled (undo.canUndo());
    redoButton.setEnabled (undo.canRedo());
    undoButton.setTooltip (undo.canUndo() ? tr (Text::undoTooltipWithAction).replace ("{name}", undo.getUndoDescription())
                                          : tr (Text::undoTooltip));
    redoButton.setTooltip (undo.canRedo() ? tr (Text::redoTooltipWithAction).replace ("{name}", undo.getRedoDescription())
                                          : tr (Text::redoTooltip));
}

bool WaveSketchEditor::keyPressed (const juce::KeyPress& key)
{
    auto& undo = audioProcessor.getUndoManager();
    const auto mods = key.getModifiers();

    if (mods.isCommandDown() && key.getKeyCode() == 'Z' && ! mods.isShiftDown())
    {
        undo.undo();
        return true;
    }

    if (mods.isCommandDown() && (key.getKeyCode() == 'Y' || (key.getKeyCode() == 'Z' && mods.isShiftDown())))
    {
        undo.redo();
        return true;
    }

    return false;
}

//==============================================================================
void WaveSketchEditor::openWaveformFile()
{
    fileChooser = std::make_unique<juce::FileChooser> (tr (Text::dialogOpenTitle), getWaveformFolder(),
                                                       juce::String ("*") + kWaveformFileExtension);

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& chooser)
    {
        const auto file = chooser.getResult();
        if (file == juce::File())
            return;

        rememberWaveformFolder (file);
        auto error = FileError::none;

        if (const auto state = loadWaveformFile (file, error))
            audioProcessor.applyWaveformChange (*state, tr (Text::actionOpenFile).replace ("{name}", file.getFileNameWithoutExtension()));
        else
            showError (tr (error == FileError::notXml ? Text::errorNotXml : Text::errorInvalidWaveform));
    });
}

void WaveSketchEditor::saveWaveformFile()
{
    const auto folder = getWaveformFolder();
    folder.createDirectory();

    fileChooser = std::make_unique<juce::FileChooser> (tr (Text::dialogSaveTitle),
                                                       folder.getChildFile (juce::String ("waveform") + kWaveformFileExtension),
                                                       juce::String ("*") + kWaveformFileExtension);

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;

        if (! file.hasFileExtension (kWaveformFileExtension))
            file = file.withFileExtension (kWaveformFileExtension);

        rememberWaveformFolder (file);

        if (wavesketch::saveWaveformFile (audioProcessor.getWaveformState(), file) != FileError::none)
            showError (tr (Text::errorCannotWrite).replace ("{file}", file.getFullPathName()));
    });
}

void WaveSketchEditor::showError (const juce::String& message)
{
    juce::AlertWindow::showAsync (juce::MessageBoxOptions()
                                      .withIconType (juce::MessageBoxIconType::WarningIcon)
                                      .withTitle ("WaveSketch")
                                      .withMessage (message)
                                      .withButton ("OK", 0)
                                      .withAssociatedComponent (this),
                                  nullptr);
}

//==============================================================================
void WaveSketchEditor::paintPanel (juce::Graphics& g, juce::Rectangle<int> panel, Text title) const
{
    if (panel.isEmpty())
        return;

    const auto& p = lookAndFeel.getPalette();

    if (p.handDrawn)
    {
        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (panel.toFloat().reduced (2.0f), sketch::seedFrom ("panel" + juce::String (static_cast<int> (title))),
                                              1.3f, 4.0f), 2.0f);
        g.setFont (theme::handFont (17.0f));
        g.drawText (tr (title).toLowerCase(), panel.reduced (14, 4).removeFromTop (24), juce::Justification::centredLeft);
        return;
    }

    g.setColour (p.panel);
    g.fillRoundedRectangle (panel.toFloat(), 8.0f);
    g.setColour (p.outline);
    g.drawRoundedRectangle (panel.toFloat().reduced (0.5f), 8.0f, 1.0f);

    g.setColour (p.textDim);
    g.setFont (theme::uiFont (12.5f, true));
    g.drawText (tr (title), panel.reduced (12, 6).removeFromTop (16), juce::Justification::topLeft);
}

void WaveSketchEditor::paint (juce::Graphics& g)
{
    const auto& p = lookAndFeel.getPalette();
    const auto version = juce::String ("v") + JucePlugin_VersionString;

    if (p.handDrawn)
    {
        // La feuille déchirée de la photo, à l'identique, sur le noir du fond de la photo (dans un
        // logiciel de musique) ou sur rien du tout (fenêtre sans bord de la version autonome) ;
        // puis le grand cadre au feutre du croquis autour de l'interface.
        const auto& paper = sheetPath;

        if (borderless)
            juce::DropShadow (juce::Colours::black.withAlpha (0.35f), 10, { 2, 4 }).drawForPath (g, paper);
        else
            g.fillAll (juce::Colours::black);

        g.setColour (p.background);
        g.fillPath (paper);
        {
            juce::Graphics::ScopedSaveState saveState (g);
            g.reduceClipRegion (paper);
            g.setTiledImageFill (sketch::paperTexture(), 0, 0, 1.0f);
            g.fillAll();
        }

        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (getContentArea().toFloat().expanded (11.0f),
                                              sketch::seedFrom ("outer-frame"), 1.8f, 7.0f), 2.4f);

        // Titre encadré, en haut à gauche.
        sketch::stroke (g, sketch::rectangle (titleArea.toFloat(), sketch::seedFrom ("title-box"), 1.4f, 5.0f), 2.4f);
        g.setFont (theme::handFont (28.0f));
        g.drawText ("WaveSketch", titleArea.reduced (12, 0).withTrimmedBottom (2), juce::Justification::centredLeft);
        g.setColour (p.textDim);
        g.setFont (theme::uiFont (11.5f));
        g.drawText (version, titleArea.reduced (6, 3), juce::Justification::bottomRight);

        // Étiquette « waveform » au-dessus de la zone de dessin, comme sur le croquis.
        g.setColour (p.ink);
        g.setFont (theme::handFont (19.0f));
        g.drawText (tr (Text::labelWaveform), waveformLabelArea, juce::Justification::bottomLeft);
    }
    else
    {
        g.fillAll (p.background);

        auto title = titleArea;
        g.setColour (p.text);
        g.setFont (theme::uiFont (24.0f, true));
        g.drawText ("WaveSketch", title.removeFromTop (title.getHeight() * 3 / 5), juce::Justification::bottomLeft);
        g.setColour (p.textDim);
        g.setFont (theme::uiFont (12.5f));
        g.drawText (version + juce::String::fromUTF8 (" · ") + tr (Text::appSubtitle), title, juce::Justification::topLeft);

        g.setFont (theme::uiFont (12.5f, true));
        g.drawText (tr (Text::labelWaveform).toUpperCase(), waveformLabelArea, juce::Justification::bottomLeft);
    }

    paintPanel (g, envelopePanel, Text::panelEnvelope);
    paintPanel (g, outputPanel, Text::panelOutput);
}

void WaveSketchEditor::paintOverChildren (juce::Graphics& g)
{
    const auto& p = lookAndFeel.getPalette();

    if (p.handDrawn)
    {
        // Contour du clavier au feutre (dessiné par-dessus les touches).
        g.setColour (p.ink);
        sketch::stroke (g, sketch::rectangle (keyboard.getBounds().toFloat(), sketch::seedFrom ("keyboard"), 1.2f, 4.0f), 2.2f);
    }
}

void WaveSketchEditor::layoutKnobGroup (juce::Rectangle<int> area, std::initializer_list<Knob*> knobs)
{
    area = area.reduced (8, 0).withTrimmedTop (30).withTrimmedBottom (6);
    const int width = area.getWidth() / static_cast<int> (knobs.size());

    for (auto* k : knobs)
    {
        auto cell = area.removeFromLeft (width);
        k->label.setBounds (cell.removeFromTop (26));
        k->slider.setBounds (cell.reduced (4, 0));
    }
}

juce::Rectangle<int> WaveSketchEditor::getContentArea() const
{
    // Thème papier : à l'intérieur de la feuille (plus grand rectangle qu'elle contient), en laissant
    // la place au cadre au feutre. Thème sombre : toute la fenêtre (moins une bande pour les boutons
    // de fenêtre dans la version autonome sans bord).
    if (lookAndFeel.getPalette().handDrawn)
        return sheet::innerRect (getLocalBounds().toFloat()).reduced (22.0f).toNearestInt();

    return getLocalBounds().reduced (24, 20).withTrimmedTop (borderless ? 30 : 0);
}

bool WaveSketchEditor::hitTest (int x, int y)
{
    // Fenêtre sans bord en thème papier : seule la feuille réagit à la souris. Un clic à côté
    // traverse la fenêtre et atteint ce qui se trouve derrière, comme si elle n'existait pas.
    if (borderless && lookAndFeel.getPalette().handDrawn)
        return sheetPath.contains (static_cast<float> (x), static_cast<float> (y));

    return true;
}

void WaveSketchEditor::enableBorderlessWindow (WindowControls controls)
{
    borderless = true;
    windowControls = std::move (controls);
    setOpaque (false);

    settingsButton.setIcon (IconButton::Icon::settings);
    minimiseButton.setIcon (IconButton::Icon::minimise);
    closeButton.setIcon (IconButton::Icon::close);
    addButton (settingsButton, [this] { if (windowControls.showAudioSettings) windowControls.showAudioSettings(); });
    addButton (minimiseButton, [this] { if (windowControls.minimise) windowControls.minimise(); });
    addButton (closeButton,    [this] { if (windowControls.close) windowControls.close(); });

    // Coin de redimensionnement dessiné sur la feuille (celui de JUCE tomberait hors du papier).
    setResizable (true, false);
    getConstrainer()->setFixedAspectRatio (sheet::kSheetAspectRatio);
    sheetResizer = std::make_unique<juce::ResizableCornerComponent> (this, getConstrainer());
    addAndMakeVisible (*sheetResizer);

    // Le papier lui-même sert de poignée pour déplacer la fenêtre.
    setMouseCursor (juce::MouseCursor::DraggingHandCursor);

    applyLanguage();
    resized();
    repaint();
}

void WaveSketchEditor::resized()
{
    audioProcessor.setSavedEditorSize ({ getWidth(), getHeight() });
    sheetPath = sheet::outline (getLocalBounds().toFloat());

    if (borderless)
    {
        const bool paper = lookAndFeel.getPalette().handDrawn;
        const auto bounds = getLocalBounds().toFloat();
        const int size = paper ? juce::jlimit (30, 42, getHeight() / 26) : 28;
        int index = 0;

        for (auto* b : { &settingsButton, &minimiseButton, &closeButton })
        {
            if (paper)
            {
                // Dans la partie vide en haut de la feuille, au-dessus du cadre.
                const juce::Point<float> centre { bounds.getWidth() * (0.44f + 0.065f * static_cast<float> (index)),
                                                  bounds.getHeight() * 0.11f };
                b->setBounds (juce::Rectangle<int> (size, size).withCentre (centre.toInt()));
            }
            else
            {
                b->setBounds (getWidth() - 24 - (3 - index) * (size + 6), 8, size, size);
            }
            ++index;
        }

        const auto frame = getContentArea().expanded (11);
        sheetResizer->setBounds (paper ? juce::Rectangle<int> (frame.getRight() - 4, frame.getBottom() - 4, 16, 16)
                                       : getLocalBounds().removeFromBottom (16).removeFromRight (16));
    }

    auto area = getContentArea();
    const int contentHeight = area.getHeight();

    // En-tête : titre encadré, langue et thème à gauche ; le crayon entouré à droite (comme le croquis).
    auto header = area.removeFromTop (50);
    titleArea = header.removeFromLeft (210);
    header.removeFromLeft (14);
    auto languageRow = header.removeFromLeft (80).withSizeKeepingCentre (80, 36);
    layoutButtonRow (languageRow, { &frenchButton, &englishButton }, 40, true);
    header.removeFromLeft (8);
    themeButton.setBounds (header.removeFromLeft (44).withSizeKeepingCentre (44, 44));
    modeButton.setBounds (header.removeFromRight (52).withSizeKeepingCentre (52, 52));

    // Bas : clavier, puis réglages
    keyboard.setBounds (area.removeFromBottom (juce::jlimit (48, 84, contentHeight * 11 / 100)));
    // 50 touches blanches entre C0 et C7 : le clavier occupe toute la largeur.
    keyboard.setKeyWidth (juce::jmax (9.0f, static_cast<float> (keyboard.getWidth()) / 50.0f));
    area.removeFromBottom (12);

    auto controls = area.removeFromBottom (juce::jlimit (130, 185, contentHeight * 26 / 100));
    envelopePanel = controls.removeFromLeft (controls.getWidth() * 4 / 6 - 6);
    controls.removeFromLeft (12);
    outputPanel = controls;
    layoutKnobGroup (envelopePanel, { &attackKnob, &decayKnob, &sustainKnob, &releaseKnob });
    layoutKnobGroup (outputPanel, { &gainKnob, &bendKnob });
    area.removeFromBottom (12);
    area.removeFromTop (8);

    // Milieu : zone de dessin plutôt carrée à gauche (comme sur le croquis), boutons en colonne à droite.
    const int maxDrawingWidth = juce::roundToInt (static_cast<float> (area.getHeight()) * 1.35f) + 60;
    const int columnWidth = juce::jlimit (200, 340, area.getWidth() - maxDrawingWidth - 18);
    auto column = area.removeFromRight (columnWidth);
    area.removeFromRight (18);

    waveformLabelArea = area.removeFromTop (28).withTrimmedLeft (30);
    waveformEditor.setBounds (area);

    // Colonne de droite : rangées de boutons réparties sur la hauteur de la zone de dessin.
    column.removeFromTop (28); // aligné sur le haut de la zone de dessin
    constexpr int rowCount = 7;
    const int rowHeight = juce::jlimit (28, 38, (column.getHeight() - (rowCount - 1) * 6) / rowCount);
    const int gap = juce::jlimit (6, 22, (column.getHeight() - rowCount * rowHeight) / (rowCount - 1));

    const auto nextRow = [&column, rowHeight, gap]
    {
        auto row = column.removeFromTop (rowHeight);
        column.removeFromTop (gap);
        return row;
    };

    presetBox.setBounds (nextRow());
    auto files = nextRow();
    layoutButtonRow (files, { &openButton, &saveButton }, files.getWidth() / 2, true);
    auto shapes1 = nextRow();
    layoutButtonRow (shapes1, { &sineButton, &triangleButton }, shapes1.getWidth() / 2, true);
    auto shapes2 = nextRow();
    layoutButtonRow (shapes2, { &sawButton, &squareButton }, shapes2.getWidth() / 2, true);
    auto tools = nextRow();
    layoutButtonRow (tools, { &smoothButton, &invertButton }, tools.getWidth() / 2, true);
    resetButton.setConnectedEdges (0);
    resetButton.setBounds (nextRow());
    auto history = nextRow();
    layoutButtonRow (history, { &undoButton, &redoButton }, history.getWidth() / 2, true);
}
