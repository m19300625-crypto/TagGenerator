#pragma once

#include <JuceHeader.h>
#include "TTS/TTSEngine.h"
#include "FX/FXModule.h"
#include "FX/PitchShift.h"
#include "FX/FormantShift.h"
#include "FX/Vocoder.h"
#include "FX/Distortion.h"
#include "FX/Delay.h"
#include "FX/Reverb.h"
#include "FX/Filter.h"
#include "FX/Compressor.h"
#include "Presets/PresetManager.h"
#include "Utils/AudioBufferUtils.h"

// ============================================================================
// Parameter IDs
// ============================================================================
namespace ParamID
{
    constexpr auto textInput       = "textInput";
    constexpr auto voiceSelect     = "voiceSelect";
    constexpr auto speechRate      = "speechRate";
    constexpr auto speechPitch     = "speechPitch";
    constexpr auto speechVolume    = "speechVolume";
    
    // FX Chain enable/bypass
    constexpr auto fxEnabled       = "fxEnabled";
    constexpr auto fxChainOrder    = "fxChainOrder"; // JSON array of module IDs
    
    // Pitch Shift
    constexpr auto pitchShiftEnable = "pitchShiftEnable";
    constexpr auto pitchShiftSemitones = "pitchShiftSemitones";
    constexpr auto pitchShiftFormantPreserve = "pitchShiftFormantPreserve";
    
    // Formant Shift
    constexpr auto formantShiftEnable = "formantShiftEnable";
    constexpr auto formantShiftAmount = "formantShiftAmount";
    
    // Vocoder
    constexpr auto vocoderEnable   = "vocoderEnable";
    constexpr auto vocoderBands    = "vocoderBands";
    constexpr auto vocoderCarrier  = "vocoderCarrier"; // 0=noise, 1=saw, 2=sidechain
    constexpr auto vocoderMix      = "vocoderMix";
    
    // Distortion
    constexpr auto distortionEnable = "distortionEnable";
    constexpr auto distortionType  = "distortionType"; // 0=soft, 1=hard, 2=fold, 3=bitcrush
    constexpr auto distortionDrive = "distortionDrive";
    constexpr auto distortionMix   = "distortionMix";
    
    // Delay
    constexpr auto delayEnable     = "delayEnable";
    constexpr auto delayTime       = "delayTime";
    constexpr auto delayFeedback   = "delayFeedback";
    constexpr auto delayMix        = "delayMix";
    constexpr auto delaySync       = "delaySync";
    
    // Reverb
    constexpr auto reverbEnable    = "reverbEnable";
    constexpr auto reverbRoomSize  = "reverbRoomSize";
    constexpr auto reverbDamping   = "reverbDamping";
    constexpr auto reverbWidth     = "reverbWidth";
    constexpr auto reverbMix       = "reverbMix";
    
    // Filter
    constexpr auto filterEnable    = "filterEnable";
    constexpr auto filterType      = "filterType"; // 0=LP, 1=HP, 2=BP, 3=notch
    constexpr auto filterFreq      = "filterFreq";
    constexpr auto filterResonance = "filterResonance";
    constexpr auto filterDrive     = "filterDrive";
    
    // Compressor
    constexpr auto compressorEnable = "compressorEnable";
    constexpr auto compressorThreshold = "compressorThreshold";
    constexpr auto compressorRatio = "compressorRatio";
    constexpr auto compressorAttack = "compressorAttack";
    constexpr auto compressorRelease = "compressorRelease";
    constexpr auto compressorMakeup = "compressorMakeup";
    
    // Output
    constexpr auto outputGain      = "outputGain";
    constexpr auto outputPan       = "outputPan";
    
    // Preset
    constexpr auto presetSelect    = "presetSelect";
    constexpr auto presetSave      = "presetSave";
    constexpr auto presetName      = "presetName";
    
    // Trigger
    constexpr auto triggerMode     = "triggerMode"; // 0=manual, 1=MIDI, 2=host sync
    constexpr auto midiNoteStart   = "midiNoteStart";
    constexpr auto midiChannel     = "midiChannel";
}

// ============================================================================
// FX Module IDs (for chain ordering)
// ============================================================================
namespace FXModuleID
{
    constexpr auto pitchShift   = "pitchShift";
    constexpr auto formantShift = "formantShift";
    constexpr auto vocoder      = "vocoder";
    constexpr auto distortion   = "distortion";
    constexpr auto filter       = "filter";
    constexpr auto compressor   = "compressor";
    constexpr auto delay        = "delay";
    constexpr auto reverb       = "reverb";
}

// ============================================================================
// Audio Processor
// ============================================================================
class TagGeneratorAudioProcessor : public juce::AudioProcessor
{
public:
    // -------------------------------------------------------------------------
    // Construction / Destruction
    // -------------------------------------------------------------------------
    TagGeneratorAudioProcessor();
    ~TagGeneratorAudioProcessor() override;

    // -------------------------------------------------------------------------
    // AudioProcessor overrides
    // -------------------------------------------------------------------------
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    // -------------------------------------------------------------------------
    // State Management
    // -------------------------------------------------------------------------
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // -------------------------------------------------------------------------
    // Parameter Access
    // -------------------------------------------------------------------------
    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    const juce::AudioProcessorValueTreeState& getAPVTS() const { return apvts; }

    // -------------------------------------------------------------------------
    // TTS Generation
    // -------------------------------------------------------------------------
    void generateTag(const juce::String& text);
    void triggerTag(int midiNote = 60);
    bool isGenerating() const { return isGeneratingTag; }
    float getGenerationProgress() const { return generationProgress; }

    // -------------------------------------------------------------------------
    // FX Chain Management
    // -------------------------------------------------------------------------
    void setFXChainOrder(const juce::Array<juce::String>& moduleIDs);
    juce::Array<juce::String> getFXChainOrder() const;
    FXModule* getFXModule(const juce::String& moduleID);
    void bypassFXModule(const juce::String& moduleID, bool bypass);
    bool isFXModuleBypassed(const juce::String& moduleID) const;

    // -------------------------------------------------------------------------
    // Presets
    // -------------------------------------------------------------------------
    void loadPreset(const juce::String& presetName);
    void saveUserPreset(const juce::String& presetName);
    juce::StringArray getAvailablePresets() const;
    juce::String getCurrentPresetName() const { return currentPresetName; }

    // -------------------------------------------------------------------------
    // Audio Export
    // -------------------------------------------------------------------------
    void exportLastTagAsWav(const juce::File& destinationFile);
    const juce::AudioBuffer<float>& getLastGeneratedAudio() const { return lastGeneratedAudio; }

    // -------------------------------------------------------------------------
    // MIDI Handling
    // -------------------------------------------------------------------------
    void handleMidiNoteOn(int midiChannel, int midiNote, float velocity);
    void handleMidiNoteOff(int midiChannel, int midiNote);

private:
    // -------------------------------------------------------------------------
    // Parameter Layout
    // -------------------------------------------------------------------------
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // -------------------------------------------------------------------------
    // Internal Processing
    // -------------------------------------------------------------------------
    void processTTSGeneration();
    void processFXChain(juce::AudioBuffer<float>& buffer);
    void updateFXModulesFromParameters();
    void resetFXModules();
    void applyPresetToParameters(const PresetManager::Preset& preset);

    // -------------------------------------------------------------------------
    // Members
    // -------------------------------------------------------------------------
    juce::AudioProcessorValueTreeState apvts;
    
    // TTS Engine
    std::unique_ptr<TTSEngine> ttsEngine;
    juce::String pendingText;
    juce::AudioBuffer<float> ttsOutputBuffer;
    bool isGeneratingTag = false;
    float generationProgress = 0.0f;
    
    // FX Chain
    std::unordered_map<juce::String, std::unique_ptr<FXModule>> fxModules;
    juce::Array<juce::String> fxChainOrder;
    juce::AudioBuffer<float> fxTempBuffer;
    
    // Generated Audio Storage
    juce::AudioBuffer<float> lastGeneratedAudio;
    double lastGeneratedSampleRate = 44100.0;
    
    // Presets
    std::unique_ptr<PresetManager> presetManager;
    juce::String currentPresetName;
    
    // MIDI Trigger
    int triggerMidiChannel = 0; // 0 = omni
    int triggerMidiNoteStart = 36; // C2
    std::atomic<bool> midiTriggerArmed {false};
    
    // Parameter Listeners
    std::unique_ptr<juce::AudioProcessorValueTreeState::Listener> paramListener;
    
    // Thread for TTS generation
    std::unique_ptr<juce::Thread> generationThread;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TagGeneratorAudioProcessor)
};