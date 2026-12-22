#pragma once

#include <JuceHeader.h>

// ============================================================================
// FX Module Base Class
// ============================================================================
class FXModule
{
public:
    virtual ~FXModule() = default;

    // Lifecycle
    virtual void prepare(const juce::dsp::ProcessSpec& spec) = 0;
    virtual void reset() = 0;
    
    // Processing
    virtual void process(juce::AudioBuffer<float>& buffer) = 0;
    
    // Bypass
    virtual void setBypassed(bool bypassed) { isBypassed = bypassed; }
    virtual bool isBypassed() const { return isBypassed; }
    
    // Identification
    virtual juce::String getModuleID() const = 0;
    virtual juce::String getDisplayName() const = 0;
    virtual int getNumParameters() const = 0;
    virtual juce::String getParameterID(int index) const = 0;
    virtual juce::String getParameterName(int index) const = 0;
    virtual float getParameterValue(int index) const = 0;
    virtual void setParameterValue(int index, float value) = 0;
    virtual float getParameterDefault(int index) const = 0;
    virtual juce::NormalisableRange<float> getParameterRange(int index) const = 0;

    // UI
    virtual juce::Component* createEditor() { return nullptr; }

protected:
    bool isBypassed = false;
    double sampleRate = 44100.0;
    int blockSize = 512;
    int numChannels = 2;
};

// ============================================================================
// Parameter Helper Macros
// ============================================================================
#define FX_PARAM_FLOAT(id, name, min, max, def, skew) \
    { id, name, juce::NormalisableRange<float>(min, max, 0.001f, skew), def }

#define FX_PARAM_INT(id, name, min, max, def) \
    { id, name, juce::NormalisableRange<float>((float)min, (float)max, 1.0f), (float)def }

#define FX_PARAM_BOOL(id, name, def) \
    { id, name, juce::NormalisableRange<float>(0.0f, 1.0f, 1.0f), def ? 1.0f : 0.0f }

#define FX_PARAM_CHOICE(id, name, choices, def) \
    { id, name, juce::NormalisableRange<float>(0.0f, (float)choices.size() - 1, 1.0f), (float)def }

// ============================================================================
// Utility: Parameter Storage
// ============================================================================
struct FXParameter
{
    juce::String id;
    juce::String name;
    juce::NormalisableRange<float> range;
    float defaultValue;
    float value;
    
    FXParameter() = default;
    FXParameter(const juce::String& id_, const juce::String& name_, 
                const juce::NormalisableRange<float>& range_, float defaultValue_)
        : id(id_), name(name_), range(range_), defaultValue(defaultValue_), value(defaultValue_) {}
};

class FXParameterManager
{
public:
    void addParameter(const FXParameter& param) { parameters.push_back(param); }
    
    int getNumParameters() const { return (int)parameters.size(); }
    const FXParameter& getParameter(int index) const { return parameters[index]; }
    FXParameter& getParameter(int index) { return parameters[index]; }
    
    int findParameterIndex(const juce::String& id) const
    {
        for (int i = 0; i < (int)parameters.size(); ++i)
            if (parameters[i].id == id) return i;
        return -1;
    }
    
    float getValue(const juce::String& id) const
    {
        int idx = findParameterIndex(id);
        return idx >= 0 ? parameters[idx].value : 0.0f;
    }
    
    void setValue(const juce::String& id, float value)
    {
        int idx = findParameterIndex(id);
        if (idx >= 0)
            parameters[idx].value = parameters[idx].range.convertTo0to1(value);
    }
    
    float getPlainValue(const juce::String& id) const
    {
        int idx = findParameterIndex(id);
        return idx >= 0 ? parameters[idx].range.convertFrom0to1(parameters[idx].value) : 0.0f;
    }

private:
    std::vector<FXParameter> parameters;
};

// ============================================================================
// Base Implementation with Parameter Management
// ============================================================================
class FXModuleBase : public FXModule
{
public:
    FXModuleBase(const juce::String& moduleID, const juce::String& displayName)
        : moduleID(moduleID), displayName(displayName) {}
    
    void prepare(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        blockSize = (int)spec.maximumBlockSize;
        numChannels = (int)spec.numChannels;
        prepareInternal(spec);
    }
    
    void reset() override { resetInternal(); }
    void process(juce::AudioBuffer<float>& buffer) override 
    { 
        if (!isBypassed) processInternal(buffer); 
    }
    
    juce::String getModuleID() const override { return moduleID; }
    juce::String getDisplayName() const override { return displayName; }
    int getNumParameters() const override { return paramManager.getNumParameters(); }
    juce::String getParameterID(int index) const override { return paramManager.getParameter(index).id; }
    juce::String getParameterName(int index) const override { return paramManager.getParameter(index).name; }
    float getParameterValue(int index) const override { return paramManager.getParameter(index).value; }
    void setParameterValue(int index, float value) override 
    { 
        paramManager.getParameter(index).value = value; 
        parameterChanged(index);
    }
    float getParameterDefault(int index) const override { return paramManager.getParameter(index).defaultValue; }
    juce::NormalisableRange<float> getParameterRange(int index) const override { return paramManager.getParameter(index).range; }
    
    // Helper for derived classes
    float getParam(const juce::String& id) const { return paramManager.getPlainValue(id); }
    float getParamNormalized(const juce::String& id) const { return paramManager.getValue(id); }
    void setParam(const juce::String& id, float plainValue) { paramManager.setValue(id, plainValue); }

protected:
    virtual void prepareInternal(const juce::dsp::ProcessSpec& spec) {}
    virtual void resetInternal() {}
    virtual void processInternal(juce::AudioBuffer<float>& buffer) = 0;
    virtual void parameterChanged(int paramIndex) {}
    
    void addParam(const FXParameter& param) { paramManager.addParameter(param); }
    
    const juce::String moduleID;
    const juce::String displayName;
    FXParameterManager paramManager;
};
