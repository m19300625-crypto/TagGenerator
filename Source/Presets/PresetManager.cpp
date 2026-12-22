#include "PresetManager.h"
#include <JuceHeader.h>

// ============================================================================
// Directory Management
// ============================================================================
juce::File PresetManager::getPresetsDirectory() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("TagGenerator").getChildFile("Presets");
    if (!dir.exists()) dir.createDirectory();
    return dir;
}

juce::File PresetManager::getFactoryPresetsFile() const
{
    return getPresetsDirectory().getChildFile("factory_presets.json");
}

juce::File PresetManager::getUserPresetsDirectory() const
{
    auto dir = getPresetsDirectory().getChildFile("User");
    if (!dir.exists()) dir.createDirectory();
    return dir;
}

// ============================================================================
// Factory Presets Creation
// ============================================================================
void PresetManager::loadFactoryPresets()
{
    // Try to load from file first
    auto factoryFile = getFactoryPresetsFile();
    if (factoryFile.existsAsFile())
    {
        // Load from JSON (simplified - in real impl, parse properly)
    }
    
    // Always ensure factory presets exist in memory
    createFactoryPresets();
}

void PresetManager::createFactoryPresets()
{
    // This would normally save to a JSON file
    // For now, the presets are created on-demand via the getPreset methods
}

PresetManager::Preset PresetManager::createMetroBoominPreset()
{
    Preset p;
    p.name = "Metro Boomin";
    p.isFactory = true;
    p.category = PresetCategory::Producer;
    p.description = "Signature Metro Boomin tag - deep, wide, with that iconic reverb tail";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::textInput, 0}, // Will be set by user
        {ParamID::voiceSelect, 2}, // Deep Male
        {ParamID::speechRate, 0.85f},
        {ParamID::speechPitch, 0.7f},
        {ParamID::speechVolume, 0.9f},
        {ParamID::fxEnabled, 1.0f},
        
        // Pitch down for depth
        {ParamID::pitchShiftEnable, 1.0f},
        {ParamID::pitchShiftSemitones, -3.0f},
        {ParamID::pitchShiftFormantPreserve, 1.0f},
        
        // Slight formant shift for character
        {ParamID::formantShiftEnable, 1.0f},
        {ParamID::formantShiftAmount, -0.15f},
        
        // Light vocoder for texture
        {ParamID::vocoderEnable, 1.0f},
        {ParamID::vocoderBands, 16.0f},
        {ParamID::vocoderCarrier, 0.0f}, // Noise
        {ParamID::vocoderMix, 0.15f},
        
        // Tube saturation for warmth
        {ParamID::distortionEnable, 1.0f},
        {ParamID::distortionType, 0.0f}, // Soft clip
        {ParamID::distortionDrive, 8.0f},
        {ParamID::distortionMix, 0.3f},
        
        // Filter for tone
        {ParamID::filterEnable, 1.0f},
        {ParamID::filterType, 0.0f}, // Lowpass
        {ParamID::filterFreq, 8000.0f},
        {ParamID::filterResonance, 1.2f},
        
        // Compression for consistency
        {ParamID::compressorEnable, 1.0f},
        {ParamID::compressorThreshold, -18.0f},
        {ParamID::compressorRatio, 3.5f},
        {ParamID::compressorAttack, 5.0f},
        {ParamID::compressorRelease, 150.0f},
        {ParamID::compressorMakeup, 3.0f},
        
        // Ping-pong delay for width
        {ParamID::delayEnable, 1.0f},
        {ParamID::delayTime, 375.0f},
        {ParamID::delayFeedback, 0.25f},
        {ParamID::delayMix, 0.2f},
        {ParamID::delaySync, 0.0f},
        
        // Big hall reverb
        {ParamID::reverbEnable, 1.0f},
        {ParamID::reverbRoomSize, 0.85f},
        {ParamID::reverbDamping, 0.3f},
        {ParamID::reverbWidth, 1.0f},
        {ParamID::reverbMix, 0.45f},
        
        {ParamID::outputGain, 0.0f},
        {ParamID::outputPan, 0.0f},
    };
    
    p.fxChainOrder = {
        FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder,
        FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor,
        FXModuleID::delay, FXModuleID::reverb
    };
    
    return p;
}

PresetManager::Preset PresetManager::createWheezyPreset()
{
    Preset p;
    p.name = "Wheezy";
    p.isFactory = true;
    p.category = PresetCategory::Producer;
    p.description = "Wheezy style - pitch shifted up, bright, with shimmer reverb";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 3}, // High Female
        {ParamID::speechRate, 1.1f},
        {ParamID::speechPitch, 1.3f},
        {ParamID::speechVolume, 0.85f},
        
        {ParamID::pitchShiftEnable, 1.0f},
        {ParamID::pitchShiftSemitones, 5.0f},
        {ParamID::pitchShiftFormantPreserve, 1.0f},
        
        {ParamID::formantShiftEnable, 1.0f},
        {ParamID::formantShiftAmount, 0.25f},
        
        {ParamID::vocoderEnable, 1.0f},
        {ParamID::vocoderBands, 24.0f},
        {ParamID::vocoderCarrier, 1.0f}, // Saw
        {ParamID::vocoderMix, 0.35f},
        
        {ParamID::distortionEnable, 1.0f},
        {ParamID::distortionType, 3.0f}, // Tape
        {ParamID::distortionDrive, 6.0f},
        {ParamID::distortionMix, 0.4f},
        
        {ParamID::filterEnable, 1.0f},
        {ParamID::filterType, 5.0f}, // High shelf
        {ParamID::filterFreq, 3000.0f},
        {ParamID::filterResonance, 0.8f},
        {ParamID::filterDrive, 3.0f},
        
        {ParamID::compressorEnable, 1.0f},
        {ParamID::compressorThreshold, -12.0f},
        {ParamID::compressorRatio, 4.0f},
        {ParamID::compressorAttack, 2.0f},
        {ParamID::compressorRelease, 80.0f},
        {ParamID::compressorMakeup, 2.0f},
        
        {ParamID::delayEnable, 1.0f},
        {ParamID::delayTime, 250.0f},
        {ParamID::delayFeedback, 0.3f},
        {ParamID::delayMix, 0.25f},
        
        // Shimmer reverb
        {ParamID::reverbEnable, 1.0f},
        {ParamID::reverbRoomSize, 0.7f},
        {ParamID::reverbDamping, 0.2f},
        {ParamID::reverbWidth, 1.0f},
        {ParamID::reverbMix, 0.4f},
        
        {ParamID::outputGain, 1.0f},
    };
    
    p.fxChainOrder = {
        FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder,
        FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor,
        FXModuleID::delay, FXModuleID::reverb
    };
    
    return p;
}

PresetManager::Preset PresetManager::createSouthsidePreset()
{
    Preset p;
    p.name = "Southside (808 Mafia)";
    p.isFactory = true;
    p.category = PresetCategory::Producer;
    p.description = "Dark, aggressive - pitch down, heavy compression, short delay";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 2}, // Deep Male
        {ParamID::speechRate, 0.9f},
        {ParamID::speechPitch, 0.6f},
        {ParamID::speechVolume, 1.0f},
        
        {ParamID::pitchShiftEnable, 1.0f},
        {ParamID::pitchShiftSemitones, -5.0f},
        {ParamID::pitchShiftFormantPreserve, 0.0f}, // Let formants shift for monster sound
        
        {ParamID::formantShiftEnable, 1.0f},
        {ParamID::formantShiftAmount, -0.3f},
        
        {ParamID::vocoderEnable, 0.0f},
        
        {ParamID::distortionEnable, 1.0f},
        {ParamID::distortionType, 1.0f}, // Hard clip
        {ParamID::distortionDrive, 18.0f},
        {ParamID::distortionMix, 0.6f},
        
        {ParamID::filterEnable, 1.0f},
        {ParamID::filterType, 0.0f}, // Lowpass
        {ParamID::filterFreq, 4000.0f},
        {ParamID::filterResonance, 3.0f},
        {ParamID::filterDrive, 12.0f},
        
        {ParamID::compressorEnable, 1.0f},
        {ParamID::compressorThreshold, -24.0f},
        {ParamID::compressorRatio, 8.0f},
        {ParamID::compressorAttack, 0.5f},
        {ParamID::compressorRelease, 50.0f},
        {ParamID::compressorMakeup, 12.0f},
        
        {ParamID::delayEnable, 1.0f},
        {ParamID::delayTime, 187.0f}, // 1/32 at 160 BPM
        {ParamID::delayFeedback, 0.4f},
        {ParamID::delayMix, 0.3f},
        {ParamID::delaySync, 1.0f},
        {ParamID::delaySyncNote, 2.0f}, // 1/32
        
        {ParamID::reverbEnable, 1.0f},
        {ParamID::reverbRoomSize, 0.4f},
        {ParamID::reverbDamping, 0.6f},
        {ParamID::reverbWidth, 0.6f},
        {ParamID::reverbMix, 0.25f},
        
        {ParamID::outputGain, -3.0f},
    };
    
    p.fxChainOrder = {
        FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::distortion,
        FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb
    };
    
    return p;
}

PresetManager::Preset PresetManager::createTayKeithPreset()
{
    Preset p;
    p.name = "Tay Keith";
    p.isFactory = true;
    p.category = PresetCategory::Producer;
    p.description = "Bouncy, energetic - formant shift up, fast delay, plate reverb";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, // Default Male
        {ParamID::speechRate, 1.2f},
        {ParamID::speechPitch, 1.1f},
        {ParamID::speechVolume, 0.9f},
        
        {ParamID::pitchShiftEnable, 1.0f},
        {ParamID::pitchShiftSemitones, 2.0f},
        {ParamID::pitchShiftFormantPreserve, 1.0f},
        
        {ParamID::formantShiftEnable, 1.0f},
        {ParamID::formantShiftAmount, 0.2f},
        
        {ParamID::vocoderEnable, 1.0f},
        {ParamID::vocoderBands, 12.0f},
        {ParamID::vocoderCarrier, 2.0f}, // Pulse
        {ParamID::vocoderMix, 0.2f},
        
        {ParamID::distortionEnable, 1.0f},
        {ParamID::distortionType, 0.0f}, // Soft
        {ParamID::distortionDrive, 4.0f},
        {ParamID::distortionMix, 0.25f},
        
        {ParamID::filterEnable, 0.0f},
        
        {ParamID::compressorEnable, 1.0f},
        {ParamID::compressorThreshold, -15.0f},
        {ParamID::compressorRatio, 3.0f},
        {ParamID::compressorAttack, 10.0f},
        {ParamID::compressorRelease, 200.0f},
        {ParamID::compressorMakeup, 4.0f},
        
        {ParamID::delayEnable, 1.0f},
        {ParamID::delayTime, 300.0f},
        {ParamID::delayFeedback, 0.35f},
        {ParamID::delayMix, 0.35f},
        {ParamID::delaySync, 0.0f},
        
        {ParamID::reverbEnable, 1.0f},
        {ParamID::reverbRoomSize, 0.6f},
        {ParamID::reverbDamping, 0.4f},
        {ParamID::reverbWidth, 0.8f},
        {ParamID::reverbMix, 0.3f},
        
        {ParamID::outputGain, 0.0f},
    };
    
    p.fxChainOrder = {
        FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder,
        FXModuleID::distortion, FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb
    };
    
    return p;
}

PresetManager::Preset PresetManager::createDJKhaledPreset()
{
    Preset p;
    p.name = "DJ Khaled";
    p.isFactory = true;
    p.category = PresetCategory::Producer;
    p.description = "ANOTHER ONE - loud, proud, with that signature announcer energy";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, // Default Male
        {ParamID::speechRate, 0.95f},
        {ParamID::speechPitch, 0.9f},
        {ParamID::speechVolume, 1.0f},
        
        {ParamID::pitchShiftEnable, 1.0f},
        {ParamID::pitchShiftSemitones, -2.0f},
        {ParamID::pitchShiftFormantPreserve, 1.0f},
        
        {ParamID::formantShiftEnable, 0.0f},
        
        {ParamID::vocoderEnable, 0.0f},
        
        {ParamID::distortionEnable, 1.0f},
        {ParamID::distortionType, 2.0f}, // Tube
        {ParamID::distortionDrive, 6.0f},
        {ParamID::distortionMix, 0.4f},
        
        {ParamID::filterEnable, 1.0f},
        {ParamID::filterType, 0.0f}, // Lowpass
        {ParamID::filterFreq, 10000.0f},
        {ParamID::filterResonance, 1.0f},
        
        {ParamID::compressorEnable, 1.0f},
        {ParamID::compressorThreshold, -6.0f},
        {ParamID::compressorRatio, 10.0f}, // Heavy limiting
        {ParamID::compressorAttack, 0.1f},
        {ParamID::compressorRelease, 20.0f},
        {ParamID::compressorMakeup, 15.0f},
        
        {ParamID::delayEnable, 1.0f},
        {ParamID::delayTime, 500.0f},
        {ParamID::delayFeedback, 0.3f},
        {ParamID::delayMix, 0.2f},
        
        {ParamID::reverbEnable, 1.0f},
        {ParamID::reverbRoomSize, 0.5f},
        {ParamID::reverbDamping, 0.3f},
        {ParamID::reverbWidth, 1.0f},
        {ParamID::reverbMix, 0.35f},
        
        {ParamID::outputGain, 3.0f}, // LOUD
    };
    
    p.fxChainOrder = {
        FXModuleID::pitchShift, FXModuleID::distortion, FXModuleID::filter,
        FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb
    };
    
    return p;
}

PresetManager::Preset PresetManager::createPi_errePreset()
{
    Preset p;
    p.name = "Pi'erre Bourne";
    p.isFactory = true;
    p.category = PresetCategory::Producer;
    p.description = "Dreamy, melodic - formant up, shimmer verb, subtle pitch modulation";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 3}, // High Female
        {ParamID::speechRate, 0.85f},
        {ParamID::speechPitch, 1.2f},
        {ParamID::speechVolume, 0.8f},
        
        {ParamID::pitchShiftEnable, 1.0f},
        {ParamID::pitchShiftSemitones, 3.0f},
        {ParamID::pitchShiftFormantPreserve, 1.0f},
        
        {ParamID::formantShiftEnable, 1.0f},
        {ParamID::formantShiftAmount, 0.35f},
        
        {ParamID::vocoderEnable, 1.0f},
        {ParamID::vocoderBands, 32.0f},
        {ParamID::vocoderCarrier, 4.0f}, // FM Synth
        {ParamID::vocoderMix, 0.4f},
        
        {ParamID::distortionEnable, 1.0f},
        {ParamID::distortionType, 3.0f}, // Tape
        {ParamID::distortionDrive, 3.0f},
        {ParamID::distortionMix, 0.2f},
        
        {ParamID::filterEnable, 1.0f},
        {ParamID::filterType, 5.0f}, // High shelf
        {ParamID::filterFreq, 4000.0f},
        {ParamID::filterResonance, 0.5f},
        
        {ParamID::compressorEnable, 1.0f},
        {ParamID::compressorThreshold, -18.0f},
        {ParamID::compressorRatio, 2.5f},
        {ParamID::compressorAttack, 20.0f},
        {ParamID::compressorRelease, 300.0f},
        {ParamID::compressorMakeup, 3.0f},
        
        {ParamID::delayEnable, 1.0f},
        {ParamID::delayTime, 400.0f},
        {ParamID::delayFeedback, 0.4f},
        {ParamID::delayMix, 0.3f},
        
        {ParamID::reverbEnable, 1.0f},
        {ParamID::reverbRoomSize, 0.9f},
        {ParamID::reverbDamping, 0.15f},
        {ParamID::reverbWidth, 1.0f},
        {ParamID::reverbMix, 0.5f},
        
        {ParamID::outputGain, -1.0f},
    };
    
    p.fxChainOrder = {
        FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder,
        FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor,
        FXModuleID::delay, FXModuleID::reverb
    };
    
    return p;
}

// ============================================================================
// Genre Presets
// ============================================================================
PresetManager::Preset PresetManager::createDrillPreset()
{
    Preset p;
    p.name = "UK Drill";
    p.isFactory = true;
    p.category = PresetCategory::Drill;
    p.description = "Aggressive, sliding 808-style vocals - pitch down, fast, distorted";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 2}, {ParamID::speechRate, 1.3f}, {ParamID::speechPitch, 0.5f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, -7.0f}, {ParamID::pitchShiftFormantPreserve, 0.0f},
        {ParamID::formantShiftEnable, 1.0f}, {ParamID::formantShiftAmount, -0.4f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 7.0f}, {ParamID::distortionDrive, 24.0f}, {ParamID::distortionMix, 0.7f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 0.0f}, {ParamID::filterFreq, 3000.0f}, {ParamID::filterResonance, 5.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -30.0f}, {ParamID::compressorRatio, 12.0f}, {ParamID::compressorAttack, 0.1f}, {ParamID::compressorRelease, 30.0f}, {ParamID::compressorMakeup, 18.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 125.0f}, {ParamID::delayFeedback, 0.5f}, {ParamID::delayMix, 0.4f},
        {ParamID::reverbEnable, 0.0f},
        {ParamID::outputGain, -6.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay};
    return p;
}

PresetManager::Preset PresetManager::createRagePreset()
{
    Preset p;
    p.name = "Rage/Playboi Carti";
    p.isFactory = true;
    p.category = PresetCategory::Rage;
    p.description = "High energy, bitcrushed, chaotic - the opium sound";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, {ParamID::speechRate, 1.4f}, {ParamID::speechPitch, 1.0f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, 0.0f}, {ParamID::pitchShiftFormantPreserve, 0.0f},
        {ParamID::formantShiftEnable, 1.0f}, {ParamID::formantShiftAmount, 0.5f},
        {ParamID::vocoderEnable, 1.0f}, {ParamID::vocoderBands, 8.0f}, {ParamID::vocoderCarrier, 1.0f}, {ParamID::vocoderMix, 0.6f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 5.0f}, {ParamID::distortionDrive, 12.0f}, {ParamID::distortionMix, 0.5f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 2.0f}, {ParamID::filterFreq, 2000.0f}, {ParamID::filterResonance, 8.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -20.0f}, {ParamID::compressorRatio, 6.0f}, {ParamID::compressorAttack, 1.0f}, {ParamID::compressorRelease, 100.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 150.0f}, {ParamID::delayFeedback, 0.6f}, {ParamID::delayMix, 0.5f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.3f}, {ParamID::reverbDamping, 0.8f}, {ParamID::reverbMix, 0.2f},
        {ParamID::outputGain, 0.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder, FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createBoomBapPreset()
{
    Preset p;
    p.name = "Boom Bap / 90s";
    p.isFactory = true;
    p.category = PresetCategory::BoomBap;
    p.description = "Warm, vinyl texture - tape saturation, LP filter, room verb";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, {ParamID::speechRate, 0.95f}, {ParamID::speechPitch, 0.95f},
        {ParamID::pitchShiftEnable, 0.0f},
        {ParamID::formantShiftEnable, 0.0f},
        {ParamID::vocoderEnable, 0.0f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 3.0f}, {ParamID::distortionDrive, 4.0f}, {ParamID::distortionMix, 0.3f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 0.0f}, {ParamID::filterFreq, 6000.0f}, {ParamID::filterResonance, 1.5f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -12.0f}, {ParamID::compressorRatio, 2.5f}, {ParamID::compressorAttack, 30.0f}, {ParamID::compressorRelease, 250.0f}, {ParamID::compressorMakeup, 2.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 400.0f}, {ParamID::delayFeedback, 0.2f}, {ParamID::delayMix, 0.15f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.5f}, {ParamID::reverbDamping, 0.5f}, {ParamID::reverbWidth, 0.5f}, {ParamID::reverbMix, 0.25f},
        {ParamID::outputGain, 0.0f},
    };
    p.fxChainOrder = {FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createPluggPreset()
{
    Preset p;
    p.name = "Plugg / MexikoDro";
    p.isFactory = true;
    p.category = PresetCategory::Plugg;
    p.description = "Bright, bouncy, melodic - high formants, ping-pong delay, shimmer";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 3}, {ParamID::speechRate, 1.15f}, {ParamID::speechPitch, 1.25f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, 4.0f}, {ParamID::pitchShiftFormantPreserve, 1.0f},
        {ParamID::formantShiftEnable, 1.0f}, {ParamID::formantShiftAmount, 0.3f},
        {ParamID::vocoderEnable, 1.0f}, {ParamID::vocoderBands, 16.0f}, {ParamID::vocoderCarrier, 4.0f}, {ParamID::vocoderMix, 0.3f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 0.0f}, {ParamID::distortionDrive, 2.0f}, {ParamID::distortionMix, 0.15f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 5.0f}, {ParamID::filterFreq, 5000.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -18.0f}, {ParamID::compressorRatio, 3.0f}, {ParamID::compressorAttack, 5.0f}, {ParamID::compressorRelease, 150.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 375.0f}, {ParamID::delayFeedback, 0.35f}, {ParamID::delayMix, 0.4f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.8f}, {ParamID::reverbDamping, 0.2f}, {ParamID::reverbWidth, 1.0f}, {ParamID::reverbMix, 0.45f},
        {ParamID::outputGain, 1.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder, FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createCloudRapPreset()
{
    Preset p;
    p.name = "Cloud Rap / Lo-Fi";
    p.isFactory = true;
    p.category = PresetCategory::CloudRap;
    p.description = "Hazy, washed out - heavy reverb, LP filter, tape wow/flutter";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 1}, {ParamID::speechRate, 0.8f}, {ParamID::speechPitch, 0.85f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, -2.0f}, {ParamID::pitchShiftFormantPreserve, 1.0f},
        {ParamID::formantShiftEnable, 0.0f},
        {ParamID::vocoderEnable, 0.0f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 3.0f}, {ParamID::distortionDrive, 6.0f}, {ParamID::distortionMix, 0.4f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 0.0f}, {ParamID::filterFreq, 4000.0f}, {ParamID::filterResonance, 2.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -15.0f}, {ParamID::compressorRatio, 2.0f}, {ParamID::compressorAttack, 50.0f}, {ParamID::compressorRelease, 500.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 600.0f}, {ParamID::delayFeedback, 0.5f}, {ParamID::delayMix, 0.4f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.95f}, {ParamID::reverbDamping, 0.1f}, {ParamID::reverbWidth, 1.0f}, {ParamID::reverbMix, 0.6f},
        {ParamID::outputGain, -3.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay, FXModuleID::reverb};
    return p;
}

// ============================================================================
// Creative/Utility Presets
// ============================================================================
PresetManager::Preset PresetManager::createCleanVocalPreset()
{
    Preset p;
    p.name = "Clean Vocal (No FX)";
    p.isFactory = true;
    p.category = PresetCategory::Utility;
    p.description = "Raw TTS output - use as starting point";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, {ParamID::speechRate, 1.0f}, {ParamID::speechPitch, 1.0f}, {ParamID::speechVolume, 0.8f},
        {ParamID::fxEnabled, 0.0f},
        {ParamID::outputGain, 0.0f},
    };
    p.fxChainOrder = {};
    return p;
}

PresetManager::Preset PresetManager::createRobotPreset()
{
    Preset p;
    p.name = "Robot / Vocoder";
    p.isFactory = true;
    p.category = PresetCategory::Creative;
    p.description = "Classic robotic vocoder sound";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 4}, {ParamID::speechRate, 1.0f}, {ParamID::speechPitch, 1.0f},
        {ParamID::pitchShiftEnable, 0.0f},
        {ParamID::formantShiftEnable, 0.0f},
        {ParamID::vocoderEnable, 1.0f}, {ParamID::vocoderBands, 16.0f}, {ParamID::vocoderCarrier, 1.0f}, {ParamID::vocoderMix, 0.8f},
        {ParamID::distortionEnable, 0.0f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 2.0f}, {ParamID::filterFreq, 1500.0f}, {ParamID::filterResonance, 10.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -20.0f}, {ParamID::compressorRatio, 10.0f},
        {ParamID::delayEnable, 0.0f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.3f}, {ParamID::reverbMix, 0.2f},
        {ParamID::outputGain, 0.0f},
    };
    p.fxChainOrder = {FXModuleID::vocoder, FXModuleID::filter, FXModuleID::compressor, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createAlienPreset()
{
    Preset p;
    p.name = "Alien / Weird";
    p.isFactory = true;
    p.category = PresetCategory::Creative;
    p.description = "Otherworldly - extreme formant shift, ring mod, reverse reverb";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 4}, {ParamID::speechRate, 0.7f}, {ParamID::speechPitch, 1.5f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, 12.0f}, {ParamID::pitchShiftFormantPreserve, 0.0f},
        {ParamID::formantShiftEnable, 1.0f}, {ParamID::formantShiftAmount, 1.0f},
        {ParamID::vocoderEnable, 1.0f}, {ParamID::vocoderBands, 8.0f}, {ParamID::vocoderCarrier, 0.0f}, {ParamID::vocoderMix, 0.7f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 4.0f}, {ParamID::distortionDrive, 5.0f}, {ParamID::distortionMix, 0.5f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 4.0f}, {ParamID::filterFreq, 800.0f}, {ParamID::filterResonance, 15.0f},
        {ParamID::compressorEnable, 0.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 200.0f}, {ParamID::delayFeedback, 0.7f}, {ParamID::delayMix, 0.5f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 1.0f}, {ParamID::reverbDamping, 0.0f}, {ParamID::reverbWidth, 1.0f}, {ParamID::reverbMix, 0.8f},
        {ParamID::outputGain, -6.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::vocoder, FXModuleID::distortion, FXModuleID::filter, FXModuleID::delay, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createChipmunkPreset()
{
    Preset p;
    p.name = "Chipmunk / Speed Up";
    p.isFactory = true;
    p.category = PresetCategory::Creative;
    p.description = "Classic chipmunk soul sample style - pitched up 2x";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 3}, {ParamID::speechRate, 2.0f}, {ParamID::speechPitch, 1.0f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, 12.0f}, {ParamID::pitchShiftFormantPreserve, 0.0f},
        {ParamID::formantShiftEnable, 1.0f}, {ParamID::formantShiftAmount, 0.8f},
        {ParamID::vocoderEnable, 0.0f},
        {ParamID::distortionEnable, 0.0f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 5.0f}, {ParamID::filterFreq, 8000.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -12.0f}, {ParamID::compressorRatio, 3.0f},
        {ParamID::delayEnable, 0.0f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.4f}, {ParamID::reverbMix, 0.2f},
        {ParamID::outputGain, -3.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::filter, FXModuleID::compressor, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createDeepVoicePreset()
{
    Preset p;
    p.name = "Deep / Announcer";
    p.isFactory = true;
    p.category = PresetCategory::Creative;
    p.description = "Radio announcer voice - deep, compressed, proximity effect";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 2}, {ParamID::speechRate, 0.85f}, {ParamID::speechPitch, 0.6f},
        {ParamID::pitchShiftEnable, 1.0f}, {ParamID::pitchShiftSemitones, -4.0f}, {ParamID::pitchShiftFormantPreserve, 1.0f},
        {ParamID::formantShiftEnable, 1.0f}, {ParamID::formantShiftAmount, -0.25f},
        {ParamID::vocoderEnable, 0.0f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 2.0f}, {ParamID::distortionDrive, 3.0f}, {ParamID::distortionMix, 0.2f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 5.0f}, {ParamID::filterFreq, 200.0f}, {ParamID::filterResonance, 2.0f}, {ParamID::filterDrive, 6.0f}, // Low shelf boost
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -10.0f}, {ParamID::compressorRatio, 5.0f}, {ParamID::compressorAttack, 1.0f}, {ParamID::compressorRelease, 200.0f}, {ParamID::compressorMakeup, 8.0f},
        {ParamID::delayEnable, 0.0f},
        {ParamID::reverbEnable, 1.0f}, {ParamID::reverbRoomSize, 0.2f}, {ParamID::reverbMix, 0.1f},
        {ParamID::outputGain, 2.0f},
    };
    p.fxChainOrder = {FXModuleID::pitchShift, FXModuleID::formantShift, FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::reverb};
    return p;
}

PresetManager::Preset PresetManager::createRadioPreset()
{
    Preset p;
    p.name = "Radio / Phone";
    p.isFactory = true;
    p.category = PresetCategory::Creative;
    p.description = "Lo-fi radio/telephone effect - bandpass, distortion, noise";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, {ParamID::speechRate, 1.0f}, {ParamID::speechPitch, 1.0f},
        {ParamID::pitchShiftEnable, 0.0f},
        {ParamID::formantShiftEnable, 0.0f},
        {ParamID::vocoderEnable, 0.0f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 1.0f}, {ParamID::distortionDrive, 12.0f}, {ParamID::distortionMix, 0.5f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 2.0f}, {ParamID::filterFreq, 2000.0f}, {ParamID::filterResonance, 8.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -20.0f}, {ParamID::compressorRatio, 8.0f}, {ParamID::compressorAttack, 0.5f}, {ParamID::compressorRelease, 50.0f}, {ParamID::compressorMakeup, 10.0f},
        {ParamID::delayEnable, 0.0f},
        {ParamID::reverbEnable, 0.0f},
        {ParamID::outputGain, 0.0f},
    };
    p.fxChainOrder = {FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor};
    return p;
}

PresetManager::Preset PresetManager::createMegaphonePreset()
{
    Preset p;
    p.name = "Megaphone / Protest";
    p.isFactory = true;
    p.category = PresetCategory::Creative;
    p.description = "Megaphone sound - narrow bandpass, heavy compression, feedback tone";
    p.author = "TagGenerator";
    
    p.parameters = {
        {ParamID::voiceSelect, 0}, {ParamID::speechRate, 1.1f}, {ParamID::speechPitch, 1.0f},
        {ParamID::pitchShiftEnable, 0.0f},
        {ParamID::formantShiftEnable, 0.0f},
        {ParamID::vocoderEnable, 0.0f},
        {ParamID::distortionEnable, 1.0f}, {ParamID::distortionType, 7.0f}, {ParamID::distortionDrive, 20.0f}, {ParamID::distortionMix, 0.6f},
        {ParamID::filterEnable, 1.0f}, {ParamID::filterType, 2.0f}, {ParamID::filterFreq, 1500.0f}, {ParamID::filterResonance, 20.0f},
        {ParamID::compressorEnable, 1.0f}, {ParamID::compressorThreshold, -30.0f}, {ParamID::compressorRatio, 20.0f}, {ParamID::compressorAttack, 0.1f}, {ParamID::compressorRelease, 20.0f}, {ParamID::compressorMakeup, 20.0f},
        {ParamID::delayEnable, 1.0f}, {ParamID::delayTime, 50.0f}, {ParamID::delayFeedback, 0.8f}, {ParamID::delayMix, 0.3f},
        {ParamID::reverbEnable, 0.0f},
        {ParamID::outputGain, -3.0f},
    };
    p.fxChainOrder = {FXModuleID::distortion, FXModuleID::filter, FXModuleID::compressor, FXModuleID::delay};
    return p;
}

// ============================================================================
// Public API
// ============================================================================
juce::StringArray PresetManager::getAllPresetNames() const
{
    juce::StringArray names;
    
    // Factory presets
    names.add("Metro Boomin");
    names.add("Wheezy");
    names.add("Southside (808 Mafia)");
    names.add("Tay Keith");
    names.add("DJ Khaled");
    names.add("Pi'erre Bourne");
    names.add("UK Drill");
    names.add("Rage/Playboi Carti");
    names.add("Boom Bap / 90s");
    names.add("Plugg / MexikoDro");
    names.add("Cloud Rap / Lo-Fi");
    names.add("Clean Vocal (No FX)");
    names.add("Robot / Vocoder");
    names.add("Alien / Weird");
    names.add("Chipmunk / Speed Up");
    names.add("Deep / Announcer");
    names.add("Radio / Phone");
    names.add("Megaphone / Protest");
    
    // User presets
    auto userDir = getUserPresetsDirectory();
    auto userFiles = userDir.findChildFiles(juce::File::findFiles, false, "*.json");
    for (auto& f : userFiles)
    {
        names.add(f.getFileNameWithoutExtension());
    }
    
    return names;
}

juce::StringArray PresetManager::getFactoryPresetNames() const
{
    juce::StringArray names;
    names.add("Metro Boomin");
    names.add("Wheezy");
    names.add("Southside (808 Mafia)");
    names.add("Tay Keith");
    names.add("DJ Khaled");
    names.add("Pi'erre Bourne");
    names.add("UK Drill");
    names.add("Rage/Playboi Carti");
    names.add("Boom Bap / 90s");
    names.add("Plugg / MexikoDro");
    names.add("Cloud Rap / Lo-Fi");
    names.add("Clean Vocal (No FX)");
    names.add("Robot / Vocoder");
    names.add("Alien / Weird");
    names.add("Chipmunk / Speed Up");
    names.add("Deep / Announcer");
    names.add("Radio / Phone");
    names.add("Megaphone / Protest");
    return names;
}

juce::StringArray PresetManager::getUserPresetNames() const
{
    juce::StringArray names;
    auto userDir = getUserPresetsDirectory();
    auto userFiles = userDir.findChildFiles(juce::File::findFiles, false, "*.json");
    for (auto& f : userFiles)
    {
        names.add(f.getFileNameWithoutExtension());
    }
    return names;
}

juce::StringArray PresetManager::getPresetsByCategory(const juce::String& category) const
{
    juce::StringArray names;
    auto allNames = getAllPresetNames();
    
    for (auto& name : allNames)
    {
        if (auto preset = getPreset(name))
        {
            if (preset->category == category)
                names.add(name);
        }
    }
    return names;
}

std::optional<PresetManager::Preset> PresetManager::getPreset(const juce::String& name) const
{
    // Factory presets
    if (name == "Metro Boomin") return createMetroBoominPreset();
    if (name == "Wheezy") return createWheezyPreset();
    if (name == "Southside (808 Mafia)") return createSouthsidePreset();
    if (name == "Tay Keith") return createTayKeithPreset();
    if (name == "DJ Khaled") return createDJKhaledPreset();
    if (name == "Pi'erre Bourne") return createPi_errePreset();
    if (name == "UK Drill") return createDrillPreset();
    if (name == "Rage/Playboi Carti") return createRagePreset();
    if (name == "Boom Bap / 90s") return createBoomBapPreset();
    if (name == "Plugg / MexikoDro") return createPluggPreset();
    if (name == "Cloud Rap / Lo-Fi") return createCloudRapPreset();
    if (name == "Clean Vocal (No FX)") return createCleanVocalPreset();
    if (name == "Robot / Vocoder") return createRobotPreset();
    if (name == "Alien / Weird") return createAlienPreset();
    if (name == "Chipmunk / Speed Up") return createChipmunkPreset();
    if (name == "Deep / Announcer") return createDeepVoicePreset();
    if (name == "Radio / Phone") return createRadioPreset();
    if (name == "Megaphone / Protest") return createMegaphonePreset();
    
    // User presets - load from file
    auto userFile = getUserPresetsDirectory().getChildFile(name + ".json");
    if (userFile.existsAsFile())
    {
        auto json = juce::JSON::parse(userFile);
        return varToPreset(json);
    }
    
    return std::nullopt;
}

PresetManager::Preset PresetManager::getCurrentPreset() const
{
    // Get current state as preset
    Preset p;
    p.name = "Current Settings";
    p.isFactory = false;
    
    for (auto* param : owner.getAPVTS().getParameters())
    {
        if (param->getParameterIndex() >= 0)
        {
            p.parameters[param->getParamID()] = param->getValue();
        }
    }
    
    // Get FX chain order
    auto orderStr = owner.getAPVTS().getRawParameterValue(ParamID::fxChainOrder)->loadAsString();
    p.fxChainOrder.addTokens(orderStr, ",", "");
    
    return p;
}

void PresetManager::saveUserPreset(const Preset& preset)
{
    auto file = getUserPresetsDirectory().getChildFile(preset.name + ".json");
    auto json = presetToVar(preset);
    file.replaceWithText(juce::JSON::toString(json));
}

void PresetManager::deleteUserPreset(const juce::String& name)
{
    auto file = getUserPresetsDirectory().getChildFile(name + ".json");
    if (file.existsAsFile())
        file.deleteFile();
}

// ============================================================================
// Serialization
// ============================================================================
juce::var PresetManager::presetToVar(const Preset& preset) const
{
    juce::DynamicObject::Ptr obj = new juce::DynamicObject();
    obj->setProperty("name", preset.name);
    obj->setProperty("isFactory", preset.isFactory);
    obj->setProperty("description", preset.description);
    obj->setProperty("category", preset.category);
    obj->setProperty("author", preset.author);
    obj->setProperty("version", preset.version);
    
    // Parameters
    juce::DynamicObject::Ptr paramsObj = new juce::DynamicObject();
    for (auto& [key, value] : preset.parameters)
    {
        paramsObj->setProperty(key, value);
    }
    obj->setProperty("parameters", paramsObj);
    
    // FX Chain Order
    juce::var fxChainVar = juce::var(preset.fxChainOrder);
    obj->setProperty("fxChainOrder", fxChainVar);
    
    return juce::var(obj);
}

std::optional<PresetManager::Preset> PresetManager::varToPreset(const juce::var& var) const
{
    if (!var.isObject()) return std::nullopt;
    
    auto obj = var.getDynamicObject();
    if (!obj) return std::nullopt;
    
    Preset p;
    p.name = obj->getProperty("name").toString();
    p.isFactory = obj->getProperty("isFactory");
    p.description = obj->getProperty("description").toString();
    p.category = obj->getProperty("category").toString();
    p.author = obj->getProperty("author").toString();
    p.version = (int)obj->getProperty("version");
    
    // Parameters
    if (auto paramsObj = obj->getProperty("parameters").getDynamicObject())
    {
        for (auto& prop : paramsObj->getProperties())
        {
            p.parameters[prop.name.toString()] = (float)prop.value;
        }
    }
    
    // FX Chain Order
    if (auto fxChainVar = obj->getProperty("fxChainOrder"); fxChainVar.isArray())
    {
        for (int i = 0; i < fxChainVar.size(); ++i)
        {
            p.fxChainOrder.add(fxChainVar[i].toString());
        }
    }
    
    return p;
}

// ============================================================================
// Import/Export
// ============================================================================
bool PresetManager::exportPreset(const Preset& preset, const juce::File& file)
{
    auto json = presetToVar(preset);
    return file.replaceWithText(juce::JSON::toString(json));
}

std::optional<PresetManager::Preset> PresetManager::importPreset(const juce::File& file)
{
    if (!file.existsAsFile()) return std::nullopt;
    auto json = juce::JSON::parse(file);
    return varToPreset(json);
}

bool PresetManager::exportPresetBundle(const juce::File& directory)
{
    if (!directory.exists() && !directory.createDirectory()) return false;
    
    auto allPresets = getAllPresetNames();
    for (auto& name : allPresets)
    {
        if (auto preset = getPreset(name))
        {
            auto file = directory.getChildFile(name + ".json");
            if (!exportPreset(*preset, file)) return false;
        }
    }
    return true;
}

int PresetManager::importPresetBundle(const juce::File& directory)
{
    if (!directory.exists()) return 0;
    
    int count = 0;
    auto files = directory.findChildFiles(juce::File::findFiles, false, "*.json");
    for (auto& f : files)
    {
        if (auto preset = importPreset(f))
        {
            saveUserPreset(*preset);
            count++;
        }
    }
    return count;
}