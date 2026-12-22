#include "PluginEditor.h"

// ============================================================================
// TagGeneratorAudioProcessorEditor Implementation
// ============================================================================
TagGeneratorAudioProcessorEditor::TagGeneratorAudioProcessorEditor(TagGeneratorAudioProcessor& p)
    : AudioProcessorEditor(&p), processorRef(p)
{
    // Set up components
    textInputPanel = std::make_unique<TextInputPanel>(processorRef);
    fxChainEditor = std::make_unique<FXChainEditor>(processorRef);
    presetPanel = std::make_unique<PresetPanel>(processorRef);
    meterPanel = std::make_unique<MeterPanel>(processorRef);
    
    addAndMakeVisible(textInputPanel.get());
    addAndMakeVisible(fxChainEditor.get());
    addAndMakeVisible(presetPanel.get());
    addAndMakeVisible(meterPanel.get());
    
    // Toolbar
    setupToolbar();
    
    // Progress bar
    addAndMakeVisible(progressBar);
    progressBar.setVisible(false);
    progressBar.setColour(juce::ProgressBar::foregroundColourId, juce::Colour(0xff4a9eff));
    progressBar.setColour(juce::ProgressBar::backgroundColourId, juce::Colour(0xff2a2a2a));
    
    // Status label
    addAndMakeVisible(statusLabel);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setFont(juce::Font(12.0f));
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    
    // MIDI trigger attachment
    midiTriggerAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        processorRef.getAPVTS(), ParamID::triggerMode, midiTriggerButton);
    
    // Audio transport for playback
    transportSource = std::make_unique<juce::AudioTransportSource>();
    
    // Timer for progress updates
    startTimerHz(30);
    
    // Set size
    setSize(1200, 800);
    setResizable(true, true);
    setResizeLimits(1000, 600, 1920, 1200);
}

TagGeneratorAudioProcessorEditor::~TagGeneratorAudioProcessorEditor()
{
    stopTimer();
    transportSource->stop();
}

void TagGeneratorAudioProcessorEditor::setupToolbar()
{
    addAndMakeVisible(toolbar);
    
    // Add buttons to toolbar
    toolbar.addItem(1, "Generate", "Generate tag from text", false);
    toolbar.addItem(2, "Play", "Play generated tag", false);
    toolbar.addItem(3, "Stop", "Stop playback", false);
    toolbar.addItem(4, "Export", "Export tag as WAV", false);
    toolbar.addSeparator();
    toolbar.addItem(5, "MIDI Trigger", "Enable MIDI note triggering", true);
    toolbar.addSeparator();
    toolbar.addItem(6, "Undo", "Undo", false);
    toolbar.addItem(7, "Redo", "Redo", false);
    
    // Get toolbar buttons and customize
    generateButton.setButtonText("GENERATE");
    generateButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff4a9eff));
    generateButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    generateButton.onClick = [this] { triggerGeneration(); };
    
    playButton.setButtonText("PLAY");
    playButton.onClick = [this] { playGeneratedTag(); };
    
    stopButton.setButtonText("STOP");
    stopButton.onClick = [this] { stopPlayback(); };
    
    exportButton.setButtonText("EXPORT");
    exportButton.onClick = [this] { exportGeneratedTag(); };
    
    midiTriggerButton.setButtonText("MIDI");
    midiTriggerButton.setToggleState(false, juce::dontSendNotification);
    
    toolbar.setStyle(juce::Toolbar::iconsOnly);
    toolbar.setButtonSize(32);
}

void TagGeneratorAudioProcessorEditor::layoutComponents()
{
    auto area = getLocalBounds();
    
    // Toolbar at top
    toolbar.setBounds(area.removeFromTop(40));
    
    // Status bar at bottom
    auto statusArea = area.removeFromBottom(30);
    progressBar.setBounds(statusArea.removeFromLeft(300).reduced(5));
    statusLabel.setBounds(statusArea.reduced(10));
    
    // Main content area - split into left (controls) and right (FX chain)
    auto contentArea = area;
    auto leftArea = contentArea.removeFromLeft(380);
    auto rightArea = contentArea;
    
    // Left panel: Text input, Presets, Meters
    auto leftTop = leftArea.removeFromTop(280);
    textInputPanel->setBounds(leftTop.reduced(5));
    
    auto leftMid = leftArea.removeFromTop(180);
    presetPanel->setBounds(leftMid.reduced(5));
    
    meterPanel->setBounds(leftArea.reduced(5));
    
    // Right panel: FX Chain Editor (scrollable)
    fxChainEditor->setBounds(rightArea.reduced(5));
}

void TagGeneratorAudioProcessorEditor::paint(juce::Graphics& g)
{
    // Dark theme background
    g.fillAll(juce::Colour(0xff121212));
    
    // Subtle grid pattern
    g.setColour(juce::Colour(0xff1a1a1a));
    for (int x = 0; x < getWidth(); x += 20)
        g.drawVerticalLine(x, 0, getHeight());
    for (int y = 0; y < getHeight(); y += 20)
        g.drawHorizontalLine(y, 0, getWidth());
}

void TagGeneratorAudioProcessorEditor::resized()
{
    layoutComponents();
}

void TagGeneratorAudioProcessorEditor::timerCallback()
{
    // Update progress bar during generation
    if (processorRef.isGenerating())
    {
        progressBar.setVisible(true);
        progressBar.setProgress(processorRef.getGenerationProgress());
        statusLabel.setText("Generating tag...", juce::dontSendNotification);
        generateButton.setEnabled(false);
    }
    else if (isGenerating)
    {
        // Just finished
        isGenerating = false;
        progressBar.setVisible(false);
        progressBar.setProgress(0.0f);
        statusLabel.setText("Tag generated!", juce::dontSendNotification);
        generateButton.setEnabled(true);
        
        // Auto-play if enabled
        // playGeneratedTag();
    }
    
    // Update transport position
    if (transportSource->isPlaying())
    {
        // Could update a position slider here
    }
}

bool TagGeneratorAudioProcessorEditor::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (auto& f : files)
    {
        if (f.endsWithIgnoreCase(".json")) return true;
    }
    return false;
}

void TagGeneratorAudioProcessorEditor::filesDropped(const juce::StringArray& files, int, int)
{
    for (auto& f : files)
    {
        if (f.endsWithIgnoreCase(".json"))
        {
            auto file = juce::File(f);
            if (auto preset = processorRef.getPresetManager()->importPreset(file))
            {
                processorRef.getPresetManager()->saveUserPreset(*preset);
                refreshPresetList();
                statusLabel.setText("Imported: " + preset->name, juce::dontSendNotification);
            }
        }
    }
}

void TagGeneratorAudioProcessorEditor::onTagGenerated()
{
    // Called from processor when generation completes
    isGenerating = false;
}

void TagGeneratorAudioProcessorEditor::refreshPresetList()
{
    if (presetPanel)
        presetPanel->refreshPresetList();
}

void TagGeneratorAudioProcessorEditor::triggerGeneration()
{
    auto text = textInputPanel->getText();
    if (text.isEmpty())
    {
        statusLabel.setText("Enter tag text first!", juce::dontSendNotification);
        return;
    }
    
    isGenerating = true;
    processorRef.generateTag(text);
    statusLabel.setText("Generating...", juce::dontSendNotification);
}

void TagGeneratorAudioProcessorEditor::playGeneratedTag()
{
    auto& buffer = processorRef.getLastGeneratedAudio();
    if (buffer.getNumSamples() == 0)
    {
        statusLabel.setText("No tag generated yet!", juce::dontSendNotification);
        return;
    }
    
    // Create reader source from buffer
    playbackBuffer = buffer;
    playbackPosition = 0;
    
    // Wrap in a memory buffer source
    // Note: In a real implementation, you'd use a proper AudioFormatReader
    // For now, we'll use a simple callback approach
    
    statusLabel.setText("Playing...", juce::dontSendNotification);
    // Transport would need a custom AudioSource implementation
}

void TagGeneratorAudioProcessorEditor::stopPlayback()
{
    transportSource->stop();
    statusLabel.setText("Stopped", juce::dontSendNotification);
}

void TagGeneratorAudioProcessorEditor::exportGeneratedTag()
{
    auto& buffer = processorRef.getLastGeneratedAudio();
    if (buffer.getNumSamples() == 0)
    {
        statusLabel.setText("No tag to export!", juce::dontSendNotification);
        return;
    }
    
    juce::FileChooser chooser("Export Tag as WAV",
                              juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
                              "*.wav");
    
    if (chooser.browseForFileToSave(true))
    {
        processorRef.exportLastTagAsWav(chooser.getResult());
        statusLabel.setText("Exported: " + chooser.getResult().getFileName(), juce::dontSendNotification);
    }
}