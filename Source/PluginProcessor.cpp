#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <sstream>

// ============================================================================
// Parameter Layout
// ============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout TagGeneratorAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // ---- Text & Voice ----
    params.push_back(std::make_unique<juce::AudioParameterText>(ParamID::textInput, "Text Input", "Tag Generator"));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(ParamID::voiceSelect, "Voice", juce::StringArray{"Default Male", "Default Female", "Deep Male", "High Female", "Robotic"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::speechRate, "Speech Rate", 0.5f, 2.0f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::speechPitch, "Speech Pitch", 0.5f, 2.0f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::speechVolume, "Speech Volume", 0.0f, 1.0f, 0.8f));

    // ---- FX Chain ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::fxEnabled, "FX Enabled", true));
    params.push_back(std::make_unique<juce::AudioParameterText>(ParamID::fxChainOrder, "FX Chain Order", 
        FXModuleID::pitchShift + "," + FXModuleID::formantShift + "," + FXModuleID::vocoder + ","
        + FXModuleID::distortion + "," + FXModuleID::filter + "," + FXModuleID::compressor + ","
        + FXModuleID::delay + "," + FXModuleID::reverb));

    // ---- Pitch Shift ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::pitchShiftEnable, "Pitch Shift Enable", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::pitchShiftSemitones, "Pitch Shift (st)", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::pitchShiftFormantPreserve, "Formant Preserve", true));

    // ---- Formant Shift ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::formantShiftEnable, "Formant Shift Enable", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::formantShiftAmount, "Formant Shift", -1.0f, 1.0f, 0.0f));

    // ---- Vocoder ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::vocoderEnable, "Vocoder Enable", false));
    params.push_back(std::make_unique<juce::AudioParameterInt>(ParamID::vocoderBands, "Vocoder Bands", 8, 32, 16));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(ParamID::vocoderCarrier, "Carrier", juce::StringArray{"Noise", "Saw", "Sidechain"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::vocoderMix, "Vocoder Mix", 0.0f, 1.0f, 0.5f));

    // ---- Distortion ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::distortionEnable, "Distortion Enable", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(ParamID::distortionType, "Distortion Type", juce::StringArray{"Soft Clip", "Hard Clip", "Wavefold", "Bitcrush"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::distortionDrive, "Drive", 0.0f, 48.0f, 12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::distortionMix, "Mix", 0.0f, 1.0f, 0.5f));

    // ---- Delay ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::delayEnable, "Delay Enable", false));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::delayTime, "Delay Time", 1.0f, 4000.0f, 375.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::delayFeedback, "Feedback", 0.0f, 0.95f, 0.3f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::delayMix, "Delay Mix", 0.0f, 1.0f, 0.3f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::delaySync, "Tempo Sync", false));

    // ---- Reverb ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::reverbEnable, "Reverb Enable", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::reverbRoomSize, "Room Size", 0.0f, 1.0f, 0.6f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::reverbDamping, "Damping", 0.0f, 1.0f, 0.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::reverbWidth, "Width", 0.0f, 1.0f, 0.8f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::reverbMix, "Reverb Mix", 0.0f, 1.0f, 0.4f));

    // ---- Filter ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::filterEnable, "Filter Enable", false));
    params.push_back(std::make_unique<juce::AudioParameterChoice>(ParamID::filterType, "Filter Type", juce::StringArray{"Lowpass", "Highpass", "Bandpass", "Notch"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::filterFreq, "Frequency", 20.0f, 20000.0f, 1000.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::filterResonance, "Resonance", 0.1f, 20.0f, 1.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::filterDrive, "Drive", 0.0f, 24.0f, 0.0f));

    // ---- Compressor ----
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::compressorEnable, "Compressor Enable", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::compressorThreshold, "Threshold", -60.0f, 0.0f, -12.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::compressorRatio, "Ratio", 1.0f, 20.0f, 4.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::compressorAttack, "Attack (ms)", 0.1f, 100.0f, 3.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::compressorRelease, "Release (ms)", 10.0f, 2000.0f, 100.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::compressorMakeup, "Makeup Gain", 0.0f, 24.0f, 0.0f));

    // ---- Output ----
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::outputGain, "Output Gain", -24.0f, 24.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(ParamID::outputPan, "Pan", -1.0f, 1.0f, 0.0f));

    // ---- Preset ----
    params.push_back(std::make_unique<juce::AudioParameterChoice>(ParamID::presetSelect, "Preset", juce::StringArray{"<Custom>"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterBool>(ParamID::presetSave, "Save Preset", false));
    params.push_back(std::make_unique<juce::AudioParameterText>(ParamID::presetName, "Preset Name", "My Tag Preset"));

    // ---- Trigger ----
    params.push_back(std::make_unique<juce::AudioParameterChoice>(ParamID::triggerMode, "Trigger Mode", juce::StringArray{"Manual", "MIDI Note", "Host Sync"}, 0));
    params.push_back(std::make_unique<juce::AudioParameterInt>(ParamID::midiNoteStart, "MIDI Note Start", 0, 127, 36));
    params.push_back(std::make_unique<juce::AudioParameterInt>(ParamID::midiChannel, "MIDI Channel", 0, 16, 0));

    return { params.begin(), params.end() };
}

// ============================================================================
// Constructor / Destructor
// ============================================================================
TagGeneratorAudioProcessor::TagGeneratorAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
    ),
    apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Initialize TTS Engine
    ttsEngine = TTSEngine::create();
    
    // Initialize FX Modules
    fxModules[FXModuleID::pitchShift]   = std::make_unique<PitchShiftModule>();
    fxModules[FXModuleID::formantShift] = std::make_unique<FormantShiftModule>();
    fxModules[FXModuleID::vocoder]      = std::make_unique<VocoderModule>();
    fxModules[FXModuleID::distortion]   = std::make_unique<DistortionModule>();
    fxModules[FXModuleID::delay]        = std::make_unique<DelayModule>();
    fxModules[FXModuleID::reverb]       = std::make_unique<ReverbModule>();
    fxModules[FXModuleID::filter]       = std::make_unique<FilterModule>();
    fxModules[FXModuleID::compressor]   = std::make_unique<CompressorModule>();

    // Default chain order
    fxChainOrder = { FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder,
                     FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor,
                     FXModuleID::delay, FXModuleID::reverb };

    // Preset Manager
    presetManager = std::make_unique<PresetManager>(*this);
    presetManager->loadFactoryPresets();

    // Parameter listener for preset changes
    paramListener = std::make_unique<juce::AudioProcessorValueTreeState::Listener>([this](const juce::String& paramID, float)
    {
        if (paramID == ParamID::presetSave)
        {
            if (apvts.getRawParameterValue(ParamID::presetSave)->load() > 0.5f)
            {
                auto name = apvts.getRawParameterValue(ParamID::presetName)->loadAsString();
                saveUserPreset(name);
                apvts.getParameter(ParamID::presetSave)->setValueNotifyingHost(0.0f);
            }
        }
        else if (paramID == ParamID::presetSelect)
        {
            int idx = (int)apvts.getRawParameterValue(ParamID::presetSelect)->load();
            if (idx > 0)
            {
                auto presets = presetManager->getAllPresetNames();
                if (idx - 1 < presets.size())
                    loadPreset(presets[idx - 1]);
            }
        }
        else if (paramID == ParamID::fxChainOrder)
        {
            auto orderStr = apvts.getRawParameterValue(ParamID::fxChainOrder)->loadAsString();
            juce::StringArray parts;
            parts.addTokens(orderStr, ",", "");
            fxChainOrder.clear();
            for (auto& p : parts) fxChainOrder.add(p.trim());
        }
        updateFXModulesFromParameters();
    });
    apvts.state.addListener(paramListener.get());

    // Initialize FX modules
    resetFXModules();
}

TagGeneratorAudioProcessor::~TagGeneratorAudioProcessor()
{
    apvts.state.removeListener(paramListener.get());
    if (generationThread)
    {
        generationThread->stopThread(2000);
    }
}

// ============================================================================
// Audio Processing
// ============================================================================
void TagGeneratorAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    lastGeneratedSampleRate = sampleRate;
    
    // Prepare TTS
    ttsEngine->prepare(sampleRate);
    
    // Prepare FX modules
    juce::dsp::ProcessSpec spec{ sampleRate, (juce::uint32)samplesPerBlock, 2 };
    for (auto& [id, module] : fxModules)
    {
        module->prepare(spec);
    }
    
    // Prepare temp buffers
    fxTempBuffer.setSize(2, samplesPerBlock);
    lastGeneratedAudio.setSize(2, samplesPerBlock * 10); // Up to 10 seconds
    lastGeneratedAudio.clear();
}

void TagGeneratorAudioProcessor::releaseResources()
{
    for (auto& [id, module] : fxModules)
    {
        module->reset();
    }
    ttsEngine->release();
}

void TagGeneratorAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    
    // Clear output buffer
    buffer.clear();
    
    // Handle MIDI input for triggering
    for (const auto metadata : midiMessages)
    {
        const auto msg = metadata.getMessage();
        if (msg.isNoteOn())
        {
            handleMidiNoteOn(msg.getChannel(), msg.getNoteNumber(), msg.getVelocity());
        }
        else if (msg.isNoteOff())
        {
            handleMidiNoteOff(msg.getChannel(), msg.getNoteNumber());
        }
    }
    
    // If we have generated audio to play, output it
    if (lastGeneratedAudio.getNumSamples() > 0 && midiTriggerArmed.load())
    {
        // For now, just pass through - in real implementation, 
        // you'd have a sampler/playback engine here
        midiTriggerArmed.store(false);
    }
    
    // Process any pending TTS generation (runs async, but we check completion)
    if (isGeneratingTag)
    {
        processTTSGeneration();
    }
}

// ============================================================================
// TTS Generation
// ============================================================================
void TagGeneratorAudioProcessor::generateTag(const juce::String& text)
{
    if (isGeneratingTag) return;
    
    pendingText = text;
    isGeneratingTag = true;
    generationProgress = 0.0f;
    
    // Start generation on background thread
    generationThread = std::make_unique<juce::Thread>("TTS Generation");
    generationThread->startThread([this]()
    {
        // Get TTS parameters
        auto voiceIdx = (int)apvts.getRawParameterValue(ParamID::voiceSelect)->load();
        auto rate = apvts.getRawParameterValue(ParamID::speechRate)->load();
        auto pitch = apvts.getRawParameterValue(ParamID::speechPitch)->load();
        auto volume = apvts.getRawParameterValue(ParamID::speechVolume)->load();
        
        // Generate TTS audio
        ttsOutputBuffer.clear();
        bool success = ttsEngine->speak(pendingText, voiceIdx, rate, pitch, volume, ttsOutputBuffer, 
            [this](float progress) { generationProgress = progress * 0.5f; });
        
        if (success)
        {
            // Apply FX chain
            generationProgress = 0.5f;
            processFXChain(ttsOutputBuffer);
            
            // Store result
            lastGeneratedAudio.setSize(ttsOutputBuffer.getNumChannels(), ttsOutputBuffer.getNumSamples());
            lastGeneratedAudio.copyFrom(0, 0, ttsOutputBuffer, 0, 0, ttsOutputBuffer.getNumSamples());
            if (ttsOutputBuffer.getNumChannels() > 1)
                lastGeneratedAudio.copyFrom(1, 0, ttsOutputBuffer, 1, 0, ttsOutputBuffer.getNumSamples());
            
            // Apply output gain/pan
            auto gain = juce::Decibels::decibelsToGain(apvts.getRawParameterValue(ParamID::outputGain)->load());
            auto pan = apvts.getRawParameterValue(ParamID::outputPan)->load();
            AudioBufferUtils::applyGainPan(lastGeneratedAudio, gain, pan);
            
            generationProgress = 1.0f;
        }
        
        isGeneratingTag = false;
        pendingText = "";
        
        // Trigger UI update
        if (auto* editor = dynamic_cast<TagGeneratorAudioProcessorEditor*>(getActiveEditor()))
        {
            editor->onTagGenerated();
        }
    });
}

void TagGeneratorAudioProcessor::processTTSGeneration()
{
    // Called from audio thread to check progress
    // Actual work happens in background thread
}

void TagGeneratorAudioProcessor::triggerTag(int midiNote)
{
    if (isGeneratingTag) return;
    
    auto text = apvts.getRawParameterValue(ParamID::textInput)->loadAsString();
    if (text.isNotEmpty())
    {
        generateTag(text);
        midiTriggerArmed.store(true);
    }
}

// ============================================================================
// FX Chain Processing
// ============================================================================
void TagGeneratorAudioProcessor::processFXChain(juce::AudioBuffer<float>& buffer)
{
    if (!apvts.getRawParameterValue(ParamID::fxEnabled)->load())
        return;
    
    // Ensure temp buffer is large enough
    if (fxTempBuffer.getNumSamples() < buffer.getNumSamples())
        fxTempBuffer.setSize(buffer.getNumChannels(), buffer.getNumSamples());
    
    // Process each module in chain order
    for (const auto& moduleID : fxChainOrder)
    {
        auto it = fxModules.find(moduleID);
        if (it != fxModules.end() && !it->second->isBypassed())
        {
            it->second->process(buffer);
        }
    }
}

void TagGeneratorAudioProcessor::updateFXModulesFromParameters()
{
    // Pitch Shift
    if (auto* m = dynamic_cast<PitchShiftModule*>(getFXModule(FXModuleID::pitchShift)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::pitchShiftEnable)->load());
        m->setSemitones(apvts.getRawParameterValue(ParamID::pitchShiftSemitones)->load());
        m->setFormantPreserve(apvts.getRawParameterValue(ParamID::pitchShiftFormantPreserve)->load());
    }
    
    // Formant Shift
    if (auto* m = dynamic_cast<FormantShiftModule*>(getFXModule(FXModuleID::formantShift)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::formantShiftEnable)->load());
        m->setAmount(apvts.getRawParameterValue(ParamID::formantShiftAmount)->load());
    }
    
    // Vocoder
    if (auto* m = dynamic_cast<VocoderModule*>(getFXModule(FXModuleID::vocoder)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::vocoderEnable)->load());
        m->setBands((int)apvts.getRawParameterValue(ParamID::vocoderBands)->load());
        m->setCarrierType((int)apvts.getRawParameterValue(ParamID::vocoderCarrier)->load());
        m->setMix(apvts.getRawParameterValue(ParamID::vocoderMix)->load());
    }
    
    // Distortion
    if (auto* m = dynamic_cast<DistortionModule*>(getFXModule(FXModuleID::distortion)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::distortionEnable)->load());
        m->setType((int)apvts.getRawParameterValue(ParamID::distortionType)->load());
        m->setDrive(apvts.getRawParameterValue(ParamID::distortionDrive)->load());
        m->setMix(apvts.getRawParameterValue(ParamID::distortionMix)->load());
    }
    
    // Delay
    if (auto* m = dynamic_cast<DelayModule*>(getFXModule(FXModuleID::delay)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::delayEnable)->load());
        m->setTime(apvts.getRawParameterValue(ParamID::delayTime)->load());
        m->setFeedback(apvts.getRawParameterValue(ParamID::delayFeedback)->load());
        m->setMix(apvts.getRawParameterValue(ParamID::delayMix)->load());
        m->setSync(apvts.getRawParameterValue(ParamID::delaySync)->load());
        m->setSampleRate(lastGeneratedSampleRate);
    }
    
    // Reverb
    if (auto* m = dynamic_cast<ReverbModule*>(getFXModule(FXModuleID::reverb)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::reverbEnable)->load());
        m->setRoomSize(apvts.getRawParameterValue(ParamID::reverbRoomSize)->load());
        m->setDamping(apvts.getRawParameterValue(ParamID::reverbDamping)->load());
        m->setWidth(apvts.getRawParameterValue(ParamID::reverbWidth)->load());
        m->setMix(apvts.getRawParameterValue(ParamID::reverbMix)->load());
    }
    
    // Filter
    if (auto* m = dynamic_cast<FilterModule*>(getFXModule(FXModuleID::filter)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::filterEnable)->load());
        m->setType((int)apvts.getRawParameterValue(ParamID::filterType)->load());
        m->setFrequency(apvts.getRawParameterValue(ParamID::filterFreq)->load());
        m->setResonance(apvts.getRawParameterValue(ParamID::filterResonance)->load());
        m->setDrive(apvts.getRawParameterValue(ParamID::filterDrive)->load());
    }
    
    // Compressor
    if (auto* m = dynamic_cast<CompressorModule*>(getFXModule(FXModuleID::compressor)))
    {
        m->setEnabled(apvts.getRawParameterValue(ParamID::compressorEnable)->load());
        m->setThreshold(apvts.getRawParameterValue(ParamID::compressorThreshold)->load());
        m->setRatio(apvts.getRawParameterValue(ParamID::compressorRatio)->load());
        m->setAttack(apvts.getRawParameterValue(ParamID::compressorAttack)->load());
        m->setRelease(apvts.getRawParameterValue(ParamID::compressorRelease)->load());
        m->setMakeupGain(apvts.getRawParameterValue(ParamID::compressorMakeup)->load());
    }
}

void TagGeneratorAudioProcessor::resetFXModules()
{
    for (auto& [id, module] : fxModules)
    {
        module->reset();
    }
    updateFXModulesFromParameters();
}

void TagGeneratorAudioProcessor::setFXChainOrder(const juce::Array<juce::String>& moduleIDs)
{
    fxChainOrder = moduleIDs;
    juce::String orderStr;
    for (int i = 0; i < fxChainOrder.size(); ++i)
    {
        if (i > 0) orderStr += ",";
        orderStr += fxChainOrder[i];
    }
    apvts.getParameter(ParamID::fxChainOrder)->setValueNotifyingHost(orderStr);
}

juce::Array<juce::String> TagGeneratorAudioProcessor::getFXChainOrder() const
{
    return fxChainOrder;
}

FXModule* TagGeneratorAudioProcessor::getFXModule(const juce::String& moduleID)
{
    auto it = fxModules.find(moduleID);
    return it != fxModules.end() ? it->second.get() : nullptr;
}

void TagGeneratorAudioProcessor::bypassFXModule(const juce::String& moduleID, bool bypass)
{
    if (auto* m = getFXModule(moduleID))
        m->setBypassed(bypass);
}

bool TagGeneratorAudioProcessor::isFXModuleBypassed(const juce::String& moduleID) const
{
    auto it = fxModules.find(moduleID);
    return it != fxModules.end() && it->second->isBypassed();
}

// ============================================================================
// Preset Management
// ============================================================================
void TagGeneratorAudioProcessor::loadPreset(const juce::String& presetName)
{
    auto preset = presetManager->getPreset(presetName);
    if (preset.hasValue())
    {
        applyPresetToParameters(preset.get());
        currentPresetName = presetName;
        
        // Update preset selector
        auto presets = presetManager->getAllPresetNames();
        int idx = presets.indexOf(presetName);
        if (idx >= 0)
            apvts.getParameter(ParamID::presetSelect)->setValueNotifyingHost(idx + 1); // +1 for "<Custom>"
    }
}

void TagGeneratorAudioProcessor::saveUserPreset(const juce::String& presetName)
{
    PresetManager::Preset preset;
    preset.name = presetName;
    preset.isFactory = false;
    
    // Save all parameters
    for (auto* param : apvts.getParameters())
    {
        if (param->getParameterIndex() >= 0) // Skip text params
        {
            preset.parameters[param->getParamID()] = param->getValue();
        }
    }
    
    // Save FX chain order
    preset.fxChainOrder = fxChainOrder;
    
    presetManager->saveUserPreset(preset);
    
    // Refresh preset list in UI
    if (auto* editor = dynamic_cast<TagGeneratorAudioProcessorEditor*>(getActiveEditor()))
    {
        editor->refreshPresetList();
    }
}

juce::StringArray TagGeneratorAudioProcessor::getAvailablePresets() const
{
    return presetManager->getAllPresetNames();
}

void TagGeneratorAudioProcessor::applyPresetToParameters(const PresetManager::Preset& preset)
{
    // Apply parameters
    for (const auto& [paramID, value] : preset.parameters)
    {
        if (auto* param = apvts.getParameter(paramID))
        {
            param->setValueNotifyingHost(value);
        }
    }
    
    // Apply FX chain order
    if (!preset.fxChainOrder.isEmpty())
    {
        fxChainOrder = preset.fxChainOrder;
        juce::String orderStr;
        for (int i = 0; i < fxChainOrder.size(); ++i)
        {
            if (i > 0) orderStr += ",";
            orderStr += fxChainOrder[i];
        }
        apvts.getParameter(ParamID::fxChainOrder)->setValueNotifyingHost(orderStr);
    }
    
    updateFXModulesFromParameters();
}

// ============================================================================
// Audio Export
// ============================================================================
void TagGeneratorAudioProcessor::exportLastTagAsWav(const juce::File& destinationFile)
{
    if (lastGeneratedAudio.getNumSamples() == 0) return;
    
    juce::AudioFormatManager formatManager;
    formatManager.registerBasicFormats();
    
    std::unique_ptr<juce::AudioFormatWriter> writer(
        formatManager.findFormatForFileExtension(".wav")->createWriterFor(
            new juce::FileOutputStream(destinationFile),
            lastGeneratedSampleRate,
            lastGeneratedAudio.getNumChannels(),
            24,
            {},
            0
        )
    );
    
    if (writer)
    {
        writer->writeFromAudioSampleBuffer(lastGeneratedAudio, 0, lastGeneratedAudio.getNumSamples());
    }
}

// ============================================================================
// MIDI Handling
// ============================================================================
void TagGeneratorAudioProcessor::handleMidiNoteOn(int midiChannel, int midiNote, float velocity)
{
    auto triggerMode = (int)apvts.getRawParameterValue(ParamID::triggerMode)->load();
    auto startNote = (int)apvts.getRawParameterValue(ParamID::midiNoteStart)->load();
    auto channel = (int)apvts.getRawParameterValue(ParamID::midiChannel)->load();
    
    if (triggerMode == 1) // MIDI Note trigger
    {
        bool channelMatch = (channel == 0 || channel == midiChannel);
        if (channelMatch && midiNote >= startNote && midiNote < startNote + 12) // 1 octave range
        {
            triggerTag(midiNote);
        }
    }
}

void TagGeneratorAudioProcessor::handleMidiNoteOff(int midiChannel, int midiNote)
{
    // Could implement note-off behavior (e.g., stop tag playback)
}

// ============================================================================
// State Management
// ============================================================================
void TagGeneratorAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    
    // Add custom data
    state.setProperty("currentPreset", currentPresetName, nullptr);
    state.setProperty("fxChainOrder", juce::String::join(fxChainOrder, ","), nullptr);
    
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void TagGeneratorAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
        
        currentPresetName = xml->getStringAttribute("currentPreset", "");
        auto orderStr = xml->getStringAttribute("fxChainOrder", "");
        if (orderStr.isNotEmpty())
        {
            fxChainOrder.clear();
            fxChainOrder.addTokens(orderStr, ",", "");
        }
        
        updateFXModulesFromParameters();
    }
}

// ============================================================================
// Editor Creation
// ============================================================================
juce::AudioProcessorEditor* TagGeneratorAudioProcessor::createEditor()
{
    return new TagGeneratorAudioProcessorEditor(*this);
}