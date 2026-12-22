#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

// ============================================================================
// Preset Management
// ============================================================================
class PresetManager
{
public:
    struct Preset
    {
        juce::String name;
        bool isFactory = false;
        juce::String description;
        juce::String category; // "Trap", "Drill", "Boom Bap", "Rage", etc.
        std::unordered_map<juce::String, float> parameters;
        juce::Array<juce::String> fxChainOrder;
        juce::String author;
        int version = 1;
    };

    PresetManager(TagGeneratorAudioProcessor& processor) : owner(processor) {}

    void loadFactoryPresets();
    void saveUserPreset(const Preset& preset);
    void deleteUserPreset(const juce::String& name);
    
    juce::StringArray getAllPresetNames() const;
    juce::StringArray getFactoryPresetNames() const;
    juce::StringArray getUserPresetNames() const;
    juce::StringArray getPresetsByCategory(const juce::String& category) const;
    
    std::optional<Preset> getPreset(const juce::String& name) const;
    Preset getCurrentPreset() const;

    // Import/Export
    bool exportPreset(const Preset& preset, const juce::File& file);
    std::optional<Preset> importPreset(const juce::File& file);
    bool exportPresetBundle(const juce::File& directory);
    int importPresetBundle(const juce::File& directory);

private:
    TagGeneratorAudioProcessor& owner;
    
    juce::File getPresetsDirectory() const;
    juce::File getFactoryPresetsFile() const;
    juce::File getUserPresetsDirectory() const;
    
    void createFactoryPresets();
    Preset createMetroBoominPreset();
    Preset createWheezyPreset();
    Preset createSouthsidePreset();
    Preset createTayKeithPreset();
    Preset createDJKhaledPreset();
    Preset createPi_errePreset();
    Preset createDrillPreset();
    Preset createRagePreset();
    Preset createBoomBapPreset();
    Preset createPluggPreset();
    Preset createCloudRapPreset();
    Preset createCleanVocalPreset();
    Preset createRobotPreset();
    Preset createAlienPreset();
    Preset createChipmunkPreset();
    Preset createDeepVoicePreset();
    Preset createRadioPreset();
    Preset createMegaphonePreset();
    
    // Serialization
    juce::var presetToVar(const Preset& preset) const;
    std::optional<Preset> varToPreset(const juce::var& var) const;
};

// ============================================================================
// Preset Categories
// ============================================================================
namespace PresetCategory
{
    constexpr auto Trap       = "Trap";
    constexpr auto Drill      = "Drill";
    constexpr auto BoomBap    = "Boom Bap";
    constexpr auto Rage       = "Rage";
    constexpr auto Plugg      = "Plugg";
    constexpr auto CloudRap   = "Cloud Rap";
    constexpr auto Producer   = "Producer Styles";
    constexpr auto Creative   = "Creative/FX";
    constexpr auto Utility    = "Utility";
}
