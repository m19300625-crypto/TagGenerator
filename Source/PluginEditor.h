#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "FX/FXModule.h"

// ============================================================================
// Forward Declarations
// ============================================================================
class FXChainEditor;
class FXModuleEditor;
class PresetPanel;
class TextInputPanel;
class MeterPanel;

// ============================================================================
// Main Editor
// ============================================================================
class TagGeneratorAudioProcessorEditor : public juce::AudioProcessorEditor,
                                          public juce::Timer,
                                          public juce::FileDragAndDropTarget
{
public:
    TagGeneratorAudioProcessorEditor(TagGeneratorAudioProcessor&);
    ~TagGeneratorAudioProcessorEditor() override;

    // AudioProcessorEditor
    void paint(juce::Graphics&) override;
    void resized() override;
    
    // Timer
    void timerCallback() override;
    
    // Drag and Drop
    bool isInterestedInFileDrag(const juce::StringArray& files) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;
    
    // Callbacks from processor
    void onTagGenerated();
    void refreshPresetList();

private:
    // UI Components
    std::unique_ptr<TextInputPanel> textInputPanel;
    std::unique_ptr<FXChainEditor> fxChainEditor;
    std::unique_ptr<PresetPanel> presetPanel;
    std::unique_ptr<MeterPanel> meterPanel;
    
    // Toolbar
    juce::Toolbar toolbar;
    juce::TextButton generateButton{"GENERATE"};
    juce::TextButton playButton{"PLAY"};
    juce::TextButton stopButton{"STOP"};
    juce::TextButton exportButton{"EXPORT"};
    juce::ToggleButton midiTriggerButton{"MIDI Trigger"};
    juce::Label statusLabel;
    
    // Progress
    juce::ProgressBar progressBar;
    bool isGenerating = false;
    
    // Audio playback for generated tag
    std::unique_ptr<juce::AudioFormatReaderSource> playbackSource;
    std::unique_ptr<juce::AudioTransportSource> transportSource;
    juce::AudioBuffer<float> playbackBuffer;
    int playbackPosition = 0;
    
    // Layout
    void setupToolbar();
    void layoutComponents();
    
    // Generation
    void triggerGeneration();
    void playGeneratedTag();
    void stopPlayback();
    void exportGeneratedTag();
    
    // Parameter attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> midiTriggerAttachment;
    
    TagGeneratorAudioProcessor& processorRef;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TagGeneratorAudioProcessorEditor)
};

// ============================================================================
// Text Input Panel
// ============================================================================
class TextInputPanel : public juce::Component,
                        public juce::TextEditor::Listener
{
public:
    TextInputPanel(TagGeneratorAudioProcessor& p) : processor(p)
    {
        addAndMakeVisible(textLabel);
        textLabel.setText("Tag Text:", juce::dontSendNotification);
        textLabel.setFont(juce::Font(14.0f, juce::Font::bold));
        
        addAndMakeVisible(textEditor);
        textEditor.setMultiLine(true);
        textEditor.setReturnKeyStartsNewLine(true);
        textEditor.setFont(juce::Font(16.0f));
        textEditor.setText("TAG GENERATOR");
        textEditor.addListener(this);
        
        addAndMakeVisible(voiceLabel);
        voiceLabel.setText("Voice:", juce::dontSendNotification);
        
        addAndMakeVisible(voiceCombo);
        voiceCombo.addItemList({"Default Male", "Default Female", "Deep Male", "High Female", "Robotic"}, 1);
        voiceCombo.setSelectedId(1);
        
        addAndMakeVisible(rateLabel);
        rateLabel.setText("Rate:", juce::dontSendNotification);
        
        addAndMakeVisible(rateSlider);
        rateSlider.setRange(0.5, 2.0, 0.01);
        rateSlider.setValue(1.0);
        rateSlider.setTextValueSuffix("x");
        
        addAndMakeVisible(pitchLabel);
        pitchLabel.setText("Pitch:", juce::dontSendNotification);
        
        addAndMakeVisible(pitchSlider);
        pitchSlider.setRange(0.5, 2.0, 0.01);
        pitchSlider.setValue(1.0);
        pitchSlider.setTextValueSuffix("x");
        
        addAndMakeVisible(volLabel);
        volLabel.setText("Volume:", juce::dontSendNotification);
        
        addAndMakeVisible(volSlider);
        volSlider.setRange(0.0, 1.0, 0.01);
        volSlider.setValue(0.8);
        
        // Attach to parameters
        voiceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.getAPVTS(), ParamID::voiceSelect, voiceCombo);
        rateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.getAPVTS(), ParamID::speechRate, rateSlider);
        pitchAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.getAPVTS(), ParamID::speechPitch, pitchSlider);
        volAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.getAPVTS(), ParamID::speechVolume, volSlider);
    }
    
    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        auto rowH = 30;
        
        textLabel.setBounds(area.removeFromTop(rowH).removeFromLeft(80));
        textEditor.setBounds(area.removeFromTop(80));
        area.removeFromTop(10);
        
        auto row = area.removeFromTop(rowH);
        voiceLabel.setBounds(row.removeFromLeft(80));
        voiceCombo.setBounds(row.reduced(5, 0));
        
        row = area.removeFromTop(rowH);
        rateLabel.setBounds(row.removeFromLeft(80));
        rateSlider.setBounds(row.reduced(5, 0));
        
        row = area.removeFromTop(rowH);
        pitchLabel.setBounds(row.removeFromLeft(80));
        pitchSlider.setBounds(row.reduced(5, 0));
        
        row = area.removeFromTop(rowH);
        volLabel.setBounds(row.removeFromLeft(80));
        volSlider.setBounds(row.reduced(5, 0));
    }
    
    void textEditorTextChanged(juce::TextEditor&) override
    {
        processor.getAPVTS().getParameter(ParamID::textInput)->setValueNotifyingHost(
            textEditor.getText());
    }
    
    juce::String getText() const { return textEditor.getText(); }

private:
    TagGeneratorAudioProcessor& processor;
    
    juce::Label textLabel, voiceLabel, rateLabel, pitchLabel, volLabel;
    juce::TextEditor textEditor;
    juce::ComboBox voiceCombo;
    juce::Slider rateSlider{juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight};
    juce::Slider pitchSlider{juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight};
    juce::Slider volSlider{juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight};
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> voiceAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pitchAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volAttachment;
};

// ============================================================================
// FX Chain Editor (Visual Rack)
// ============================================================================
class FXChainEditor : public juce::Component,
                       public juce::DragAndDropContainer
{
public:
    FXChainEditor(TagGeneratorAudioProcessor& p) : processor(p)
    {
        setOpaque(true);
        
        // Header
        addAndMakeVisible(chainLabel);
        chainLabel.setText("FX CHAIN (Drag to Reorder)", juce::dontSendNotification);
        chainLabel.setFont(juce::Font(13.0f, juce::Font::bold));
        chainLabel.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
        
        // Add module slots
        rebuildChain();
    }
    
    void rebuildChain()
    {
        // Clear existing
        for (auto* m : moduleEditors)
            removeChildComponent(m);
        moduleEditors.clear();
        
        // Get chain order from processor
        auto order = processor.getFXChainOrder();
        
        // Create editor for each module
        for (const auto& moduleID : order)
        {
            if (auto* module = processor.getFXModule(moduleID))
            {
                auto* editor = new FXModuleEditor(*module, processor, moduleID);
                moduleEditors.push_back(editor);
                addAndMakeVisible(editor);
            }
        }
        
        resized();
    }
    
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff1e1e1e));
        
        // Draw chain connections
        g.setColour(juce::Colour(0xff333333));
        for (size_t i = 1; i < moduleEditors.size(); ++i)
        {
            auto* prev = moduleEditors[i - 1];
            auto* curr = moduleEditors[i];
            
            int y = prev->getY() + prev->getHeight() / 2;
            int x1 = prev->getRight();
            int x2 = curr->getX();
            
            g.drawLine(x1, y, x2, y, 2.0f);
            
            // Arrow
            juce::Path arrow;
            arrow.startNewSubPath(x2 - 8, y - 5);
            arrow.lineTo(x2, y);
            arrow.lineTo(x2 - 8, y + 5);
            g.fillPath(arrow);
        }
    }
    
    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        
        chainLabel.setBounds(area.removeFromTop(25));
        area.removeFromTop(5);
        
        // Layout modules horizontally
        int x = area.getX();
        int y = area.getY();
        int moduleWidth = 220;
        int spacing = 15;
        
        for (auto* editor : moduleEditors)
        {
            editor->setBounds(x, y, moduleWidth, area.getHeight());
            x += moduleWidth + spacing;
        }
        
        // Set container width for scrolling if needed
        setSize(juce::jmax(getWidth(), x + 10), getHeight());
    }
    
    void refreshChain()
    {
        rebuildChain();
    }

private:
    TagGeneratorAudioProcessor& processor;
    juce::Label chainLabel;
    std::vector<FXModuleEditor*> moduleEditors;
};

// ============================================================================
// FX Module Editor (Individual Module UI)
// ============================================================================
class FXModuleEditor : public juce::Component,
                        public juce::Button::Listener,
                        public juce::Slider::Listener,
                        public juce::ComboBox::Listener,
                        public juce::DragAndDropTarget
{
public:
    FXModuleEditor(FXModule& module, TagGeneratorAudioProcessor& proc, const juce::String& id)
        : fxModule(module), processor(proc), moduleID(id)
    {
        setOpaque(true);
        
        // Header with bypass and name
        addAndMakeVisible(bypassButton);
        bypassButton.setButtonText(module.getDisplayName());
        bypassButton.setToggleState(!module.isBypassed(), juce::dontSendNotification);
        bypassButton.setClickingTogglesState(true);
        bypassButton.addListener(this);
        bypassButton.setColour(juce::TextButton::buttonOnColourId, juce::Colour(0xff4a9eff));
        bypassButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2a2a));
        
        // Drag handle
        addAndMakeVisible(dragHandle);
        dragHandle.setText("≡", juce::dontSendNotification);
        dragHandle.setFont(juce::Font(12.0f));
        dragHandle.setColour(juce::Label::textColourId, juce::Colours::grey);
        
        // Parameters
        createParameterControls();
        
        setSize(220, 400);
    }
    
    ~FXModuleEditor()
    {
        bypassButton.removeListener(this);
    }
    
    void createParameterControls()
    {
        int numParams = fxModule.getNumParameters();
        paramControls.clear();
        
        for (int i = 0; i < numParams; ++i)
        {
            auto paramID = fxModule.getParameterID(i);
            auto paramName = fxModule.getParameterName(i);
            auto range = fxModule.getParameterRange(i);
            auto defaultVal = fxModule.getParameterDefault(i);
            
            // Skip internal/bypass params
            if (paramID == "enabled" || paramID == "bypass") continue;
            
            auto* control = new ParameterControl(paramID, paramName, range, defaultVal, processor, moduleID);
            paramControls.push_back(control);
            addAndMakeVisible(control);
        }
    }
    
    void paint(juce::Graphics& g) override
    {
        // Background
        bool bypassed = fxModule.isBypassed();
        g.fillAll(bypassed ? juce::Colour(0xff1a1a1a) : juce::Colour(0xff252525));
        
        // Border
        g.setColour(bypassed ? juce::Colour(0xff333333) : juce::Colour(0xff4a9eff));
        g.drawRect(getLocalBounds(), 1);
        
        // Glow when active
        if (!bypassed)
        {
            g.setColour(juce::Colour(0x204a9eff));
            g.fillRect(getLocalBounds().reduced(1));
        }
    }
    
    void resized() override
    {
        auto area = getLocalBounds().reduced(8);
        
        // Header
        auto header = area.removeFromTop(30);
        dragHandle.setBounds(header.removeFromLeft(20));
        bypassButton.setBounds(header);
        
        area.removeFromTop(5);
        
        // Parameters
        int y = area.getY();
        for (auto* control : paramControls)
        {
            int h = control->getPreferredHeight();
            control->setBounds(area.getX(), y, area.getWidth(), h);
            y += h + 4;
        }
    }
    
    void buttonClicked(juce::Button* btn) override
    {
        if (btn == &bypassButton)
        {
            fxModule.setBypassed(!bypassButton.getToggleState());
            repaint();
        }
    }
    
    void sliderValueChanged(juce::Slider* slider) override
    {
        // Handled by ParameterControl attachments
    }
    
    void comboBoxChanged(juce::ComboBox* combo) override
    {
        // Handled by ParameterControl attachments
    }
    
    // Drag and Drop for reordering
    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&) override
    {
        return true;
    }
    
    void itemDropped(const juce::DragAndDropTarget::SourceDetails& sourceDetails) override
    {
        if (auto* source = dynamic_cast<FXModuleEditor*>(sourceDetails.sourceComponent.get()))
        {
            if (source != this)
            {
                // Reorder in processor
                auto order = processor.getFXChainOrder();
                int fromIdx = order.indexOf(source->moduleID);
                int toIdx = order.indexOf(moduleID);
                
                if (fromIdx >= 0 && toIdx >= 0)
                {
                    order.move(fromIdx, toIdx);
                    processor.setFXChainOrder(order);
                    
                    // Notify parent to rebuild
                    if (auto* parent = dynamic_cast<FXChainEditor*>(getParentComponent()))
                    {
                        parent->rebuildChain();
                    }
                }
            }
        }
    }
    
    void mouseDown(const juce::MouseEvent& e) override
    {
        if (dragHandle.getBounds().contains(e.getPosition()))
        {
            juce::DragAndDropContainer::performExternalDragDropOfFiles(
                {moduleID}, true, nullptr);
        }
    }
    
    int getPreferredHeight() const { return 400; }

private:
    // Parameter Control Sub-component
    class ParameterControl : public juce::Component
    {
    public:
        ParameterControl(const juce::String& pid, const juce::String& pname,
                         const juce::NormalisableRange<float>& range, float defVal,
                         TagGeneratorAudioProcessor& proc, const juce::String& modID)
            : paramID(pid), paramName(pname), processor(proc), moduleID(modID)
        {
            addAndMakeVisible(label);
            label.setText(paramName, juce::dontSendNotification);
            label.setFont(juce::Font(11.0f));
            label.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
            
            // Determine control type from range
            if (range.interval == 1.0f && (range.end - range.start) < 20)
            {
                // Choice/Integer parameter
                addAndMakeVisible(comboBox);
                int numSteps = (int)((range.end - range.start) / range.interval) + 1;
                for (int i = 0; i < numSteps; ++i)
                {
                    comboBox.addItem(paramName + " " + juce::String(i + 1), i + 1);
                }
                comboBox.setSelectedId((int)defVal + 1);
                comboBox.addListener(this);
                isChoice = true;
            }
            else
            {
                // Continuous parameter
                addAndMakeVisible(slider);
                slider.setRange(range.start, range.end, range.interval);
                slider.setValue(defVal);
                slider.setSliderStyle(juce::Slider::LinearHorizontal);
                slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 50, 20);
                slider.addListener(this);
                
                // Add skew if needed
                if (range.skew != 1.0f)
                {
                    slider.setSkewFactor(range.skew);
                }
            }
        }
        
        void resized() override
        {
            auto area = getLocalBounds();
            label.setBounds(area.removeFromTop(18));
            
            if (isChoice)
                comboBox.setBounds(area);
            else
                slider.setBounds(area);
        }
        
        void sliderValueChanged(juce::Slider* s) override
        {
            processor.getAPVTS().getParameter(paramID + "_" + moduleID)->setValueNotifyingHost(s->getValue());
        }
        
        void comboBoxChanged(juce::ComboBox* c) override
        {
            processor.getAPVTS().getParameter(paramID + "_" + moduleID)->setValueNotifyingHost(c->getSelectedId() - 1);
        }
        
        int getPreferredHeight() const
        {
            return isChoice ? 50 : 55;
        }
        
    private:
        juce::String paramID, paramName, moduleID;
        TagGeneratorAudioProcessor& processor;
        juce::Label label;
        juce::Slider slider{juce::Slider::LinearHorizontal, juce::Slider::TextBoxRight};
        juce::ComboBox comboBox;
        bool isChoice = false;
    };
    
    FXModule& fxModule;
    TagGeneratorAudioProcessor& processor;
    juce::String moduleID;
    
    juce::TextButton bypassButton;
    juce::Label dragHandle;
    std::vector<std::unique_ptr<ParameterControl>> paramControls;
};

// ============================================================================
// Preset Panel
// ============================================================================
class PresetPanel : public juce::Component,
                     public juce::ComboBox::Listener,
                     public juce::Button::Listener,
                     public juce::TextEditor::Listener
{
public:
    PresetPanel(TagGeneratorAudioProcessor& p) : processor(p)
    {
        addAndMakeVisible(presetLabel);
        presetLabel.setText("Preset:", juce::dontSendNotification);
        
        addAndMakeVisible(presetCombo);
        presetCombo.addListener(this);
        refreshPresetList();
        
        addAndMakeVisible(saveButton);
        saveButton.setButtonText("SAVE");
        saveButton.addListener(this);
        
        addAndMakeVisible(presetNameEditor);
        presetNameEditor.setText("My Preset");
        presetNameEditor.addListener(this);
        
        addAndMakeVisible(categoryLabel);
        categoryLabel.setText("Category:", juce::dontSendNotification);
        
        addAndMakeVisible(categoryCombo);
        categoryCombo.addItemList({"Trap", "Drill", "Boom Bap", "Rage", "Plugg", "Cloud Rap", "Producer Styles", "Creative", "Utility"}, 1);
        categoryCombo.setSelectedId(1);
        
        // Attachments
        presetAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
            processor.getAPVTS(), ParamID::presetSelect, presetCombo);
        saveAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
            processor.getAPVTS(), ParamID::presetSave, saveButton);
        nameAttachment = std::make_unique<juce::AudioProcessorValueTreeState::TextAttachment>(
            processor.getAPVTS(), ParamID::presetName, presetNameEditor);
    }
    
    void refreshPresetList()
    {
        presetCombo.clear();
        presetCombo.addItem("<Custom>", 1);
        
        auto presets = processor.getAvailablePresets();
        for (int i = 0; i < presets.size(); ++i)
        {
            presetCombo.addItem(presets[i], i + 2);
        }
        
        // Don't trigger callback during refresh
        presetCombo.setSelectedId(1, juce::dontSendNotification);
    }
    
    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        int rowH = 30;
        
        auto row = area.removeFromTop(rowH);
        presetLabel.setBounds(row.removeFromLeft(80));
        presetCombo.setBounds(row);
        
        row = area.removeFromTop(rowH);
        presetNameEditor.setBounds(row.removeFromLeft(150));
        saveButton.setBounds(row.removeFromLeft(60));
        categoryCombo.setBounds(row.reduced(5, 0));
    }
    
    void comboBoxChanged(juce::ComboBox* combo) override
    {
        if (combo == &presetCombo && combo->getSelectedId() > 1)
        {
            // Preset loading handled by processor parameter listener
        }
    }
    
    void buttonClicked(juce::Button*) override
    {
        // Save preset
        auto name = presetNameEditor.getText();
        if (name.isNotEmpty())
        {
            processor.saveUserPreset(name);
            refreshPresetList();
        }
    }
    
    void textEditorTextChanged(juce::TextEditor&) override {}

private:
    TagGeneratorAudioProcessor& processor;
    
    juce::Label presetLabel, categoryLabel;
    juce::ComboBox presetCombo, categoryCombo;
    juce::TextButton saveButton;
    juce::TextEditor presetNameEditor;
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> presetAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> saveAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::TextAttachment> nameAttachment;
};

// ============================================================================
// Meter Panel
// ============================================================================
class MeterPanel : public juce::Component, public juce::Timer
{
public:
    MeterPanel(TagGeneratorAudioProcessor& p) : processor(p)
    {
        startTimerHz(30);
        
        addAndMakeVisible(inputMeterL);
        addAndMakeVisible(inputMeterR);
        addAndMakeVisible(outputMeterL);
        addAndMakeVisible(outputMeterR);
        addAndMakeVisible(grMeter);
        
        inputMeterL.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1a1a1a));
        inputMeterR.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1a1a1a));
        outputMeterL.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1a1a1a));
        outputMeterR.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1a1a1a));
        grMeter.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1a1a1a));
    }
    
    void timerCallback() override
    {
        // Update meters from processor (would need to expose meter values)
        repaint();
    }
    
    void paint(juce::Graphics& g) override
    {
        g.fillAll(juce::Colour(0xff1e1e1e));
        
        g.setColour(juce::Colours::lightgrey);
        g.setFont(11.0f);
        g.drawText("IN", 5, 5, 30, 15, juce::Justification::left);
        g.drawText("OUT", 5, 65, 30, 15, juce::Justification::left);
        g.drawText("GR", 5, 125, 30, 15, juce::Justification::left);
    }
    
    void resized() override
    {
        auto area = getLocalBounds().reduced(10);
        int meterW = area.getWidth() - 40;
        
        inputMeterL.setBounds(40, 5, meterW, 20);
        inputMeterR.setBounds(40, 30, meterW, 20);
        outputMeterL.setBounds(40, 65, meterW, 20);
        outputMeterR.setBounds(40, 90, meterW, 20);
        grMeter.setBounds(40, 125, meterW, 20);
    }

private:
    TagGeneratorAudioProcessor& processor;
    juce::Slider inputMeterL{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    juce::Slider inputMeterR{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    juce::Slider outputMeterL{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    juce::Slider outputMeterR{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    juce::Slider grMeter{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
};
