#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Filter Module (Multi-mode with drive, envelope follower, LFO)
// ============================================================================
class FilterModule : public FXModuleBase
{
public:
    FilterModule()
        : FXModuleBase(FXModuleID::filter, "Filter")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", false));
        addParam(FX_PARAM_CHOICE("type", "Type",
            juce::StringArray{"Lowpass", "Highpass", "Bandpass", "Notch", "Peak", "LowShelf", "HighShelf", "Allpass"}, 0));
        addParam(FX_PARAM_FLOAT("freq", "Frequency", 20.0f, 20000.0f, 1000.0f, 0.3f));
        addParam(FX_PARAM_FLOAT("resonance", "Resonance", 0.1f, 20.0f, 1.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("drive", "Drive (dB)", 0.0f, 36.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 1.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("pan", "Pan", -1.0f, 1.0f, 0.0f, 1.0f));
        
        // Envelope follower
        addParam(FX_PARAM_BOOL("envEnable", "Envelope Enable", false));
        addParam(FX_PARAM_FLOAT("envAmount", "Env Amount", -1.0f, 1.0f, 0.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("envAttack", "Env Attack (ms)", 0.1f, 100.0f, 1.0f, 0.3f));
        addParam(FX_PARAM_FLOAT("envRelease", "Env Release (ms)", 1.0f, 2000.0f, 100.0f, 0.3f));
        addParam(FX_PARAM_CHOICE("envMode", "Env Mode", 
            juce::StringArray{"Frequency", "Resonance", "Drive"}, 0));
        
        // LFO
        addParam(FX_PARAM_BOOL("lfoEnable", "LFO Enable", false));
        addParam(FX_PARAM_FLOAT("lfoRate", "LFO Rate (Hz)", 0.01f, 30.0f, 1.0f, 0.3f));
        addParam(FX_PARAM_BOOL("lfoSync", "LFO Sync", false));
        addParam(FX_PARAM_CHOICE("lfoShape", "LFO Shape",
            juce::StringArray{"Sine", "Triangle", "Saw Up", "Saw Down", "Square", "S&H"}, 0));
        addParam(FX_PARAM_FLOAT("lfoAmount", "LFO Amount", 0.0f, 1.0f, 0.3f, 1.0f));
        addParam(FX_PARAM_CHOICE("lfoTarget", "LFO Target",
            juce::StringArray{"Frequency", "Resonance", "Drive", "Pan"}, 0));
        
        // Stereo
        addParam(FX_PARAM_FLOAT("stereoOffset", "Stereo Offset", -1.0f, 1.0f, 0.0f, 1.0f));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setType(int type) { setParam("type", (float)type); updateFilter(); }
    void setFrequency(float freq) { setParam("freq", freq); updateFilter(); }
    void setResonance(float res) { setParam("resonance", res); updateFilter(); }
    void setDrive(float db) { setParam("drive", db); }
    void setMix(float mix) { setParam("mix", mix); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        numChannels = (int)spec.numChannels;
        maxBlockSize = (int)spec.maximumBlockSize;
        
        // Initialize filters for each channel
        filters.clear();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            filters.emplace_back(std::make_unique<juce::dsp::IIR::Filter<float>>());
        }
        
        // Envelope follower
        envFollowerL.reset(sampleRate);
        envFollowerR.reset(sampleRate);
        
        // LFO
        lfoPhase = 0.0f;
        
        // Drive compensation
        driveGain = 1.0f;
        
        updateFilter();
    }

    void resetInternal() override
    {
        for (auto& f : filters) f->reset();
        envFollowerL.reset();
        envFollowerR.reset();
        lfoPhase = 0.0f;
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        float driveDb = getParam("drive");
        float mix = getParam("mix");
        float pan = getParam("pan");
        float stereoOffset = getParam("stereoOffset");
        
        bool envEnable = getParam("envEnable") > 0.5f;
        float envAmount = getParam("envAmount");
        int envMode = (int)getParam("envMode");
        
        bool lfoEnable = getParam("lfoEnable") > 0.5f;
        float lfoRate = getParam("lfoRate");
        bool lfoSync = getParam("lfoSync") > 0.5f;
        int lfoShape = (int)getParam("lfoShape");
        float lfoAmount = getParam("lfoAmount");
        int lfoTarget = (int)getParam("lfoTarget");
        
        // Update drive gain compensation
        driveGain = juce::Decibels::decibelsToGain(driveDb * 0.5f); // Half compensation
        
        // Update envelope follower params
        envFollowerL.setAttackRelease(getParam("envAttack"), getParam("envRelease"));
        envFollowerR.setAttackRelease(getParam("envAttack"), getParam("envRelease"));
        
        // Update LFO rate (handle sync)
        float lfoFreq = lfoRate;
        if (lfoSync)
        {
            // Sync to host tempo (simplified - 120 BPM default)
            double bpm = 120.0;
            lfoFreq = (float)(bpm / 60.0); // Quarter notes
        }
        
        // Process each channel
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            float* out = buffer.getWritePointer(ch);
            
            auto& envFollower = (ch == 0) ? envFollowerL : envFollowerR;
            float lfoPhaseCh = lfoPhase + (ch * juce::MathConstants<float>::pi * stereoOffset);
            
            for (int i = 0; i < numSamples; ++i)
            {
                float x = in[i];
                
                // Envelope follower
                float env = 0.0f;
                if (envEnable)
                {
                    env = envFollower.process(std::abs(x));
                }
                
                // LFO
                float lfo = 0.0f;
                if (lfoEnable)
                {
                    lfo = generateLFO(lfoPhaseCh, lfoShape);
                    lfoPhaseCh += lfoFreq * 2.0f * juce::MathConstants<float>::pi / sampleRate;
                }
                
                // Modulate parameters
                float modFreq = 1.0f;
                float modRes = 1.0f;
                float modDrive = 1.0f;
                float modPan = 0.0f;
                
                float baseFreq = getParam("freq");
                float baseRes = getParam("resonance");
                
                if (envEnable)
                {
                    float envMod = 1.0f + env * envAmount;
                    switch (envMode)
                    {
                        case 0: modFreq = envMod; break;
                        case 1: modRes = envMod; break;
                        case 2: modDrive = envMod; break;
                    }
                }
                
                if (lfoEnable)
                {
                    float lfoMod = 1.0f + lfo * lfoAmount;
                    switch (lfoTarget)
                    {
                        case 0: modFreq *= lfoMod; break;
                        case 1: modRes *= lfoMod; break;
                        case 2: modDrive *= lfoMod; break;
                        case 3: modPan = lfo * lfoAmount; break;
                    }
                }
                
                // Apply modulation
                float freq = baseFreq * modFreq;
                float res = baseRes * modRes;
                float drive = driveGain * modDrive;
                
                // Clamp
                freq = juce::jlimit(20.0f, 20000.0f, freq);
                res = juce::jlimit(0.1f, 50.0f, res);
                
                // Update filter if params changed significantly
                if (std::abs(freq - lastFreq[ch]) > 1.0f || std::abs(res - lastRes[ch]) > 0.01f)
                {
                    updateFilterCoeffs(ch, freq, res);
                    lastFreq[ch] = freq;
                    lastRes[ch] = res;
                }
                
                // Apply drive (pre-filter saturation)
                x *= drive;
                x = std::tanh(x); // Soft clip
                
                // Filter
                float y = filters[ch]->processSample(x);
                
                // Pan modulation
                float chPan = pan + modPan;
                
                // Mix
                out[i] = in[i] * (1.0f - mix) + y * mix;
            }
        }
    }

private:
    void updateFilter()
    {
        float freq = getParam("freq");
        float res = getParam("resonance");
        int type = (int)getParam("type");
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            updateFilterCoeffs(ch, freq, res);
        }
    }
    
    void updateFilterCoeffs(int channel, float freq, float res)
    {
        if (channel >= (int)filters.size()) return;
        
        auto* filter = filters[channel].get();
        int type = (int)getParam("type");
        
        juce::dsp::IIR::Coefficients<float>::Ptr coeffs;
        
        switch (type)
        {
            case 0: // Lowpass
                coeffs = juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, freq, res);
                break;
            case 1: // Highpass
                coeffs = juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, freq, res);
                break;
            case 2: // Bandpass
                coeffs = juce::dsp::IIR::Coefficients<float>::makeBandPass(sampleRate, freq, res);
                break;
            case 3: // Notch
                coeffs = juce::dsp::IIR::Coefficients<float>::makeNotch(sampleRate, freq, res);
                break;
            case 4: // Peak
                coeffs = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, freq, res, 1.0f);
                break;
            case 5: // Low Shelf
                coeffs = juce::dsp::IIR::Coefficients<float>::makeLowShelf(sampleRate, freq, res, 1.0f);
                break;
            case 6: // High Shelf
                coeffs = juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRate, freq, res, 1.0f);
                break;
            case 7: // Allpass
                coeffs = juce::dsp::IIR::Coefficients<float>::makeAllPass(sampleRate, freq, res);
                break;
        }
        
        if (coeffs)
        {
            *filter = juce::dsp::IIR::Filter<float>(coeffs);
        }
    }
    
    float generateLFO(float phase, int shape)
    {
        phase = std::fmod(phase, 2.0f * juce::MathConstants<float>::pi);
        
        switch (shape)
        {
            case 0: // Sine
                return std::sin(phase);
            case 1: // Triangle
                return 2.0f * std::abs(phase / juce::MathConstants<float>::pi - 1.0f) - 1.0f;
            case 2: // Saw Up
                return phase / juce::MathConstants<float>::pi - 1.0f;
            case 3: // Saw Down
                return 1.0f - phase / juce::MathConstants<float>::pi;
            case 4: // Square
                return phase < juce::MathConstants<float>::pi ? 1.0f : -1.0f;
            case 5: // S&H (sample and hold) - simplified
                return std::sin(phase * 10.0f); // Approximation
            default:
                return std::sin(phase);
        }
    }

    // Envelope Follower
    class EnvelopeFollower
    {
    public:
        EnvelopeFollower() = default;
        EnvelopeFollower(double sr) { reset(sr); }
        
        void reset(double sr = 44100.0)
        {
            sampleRate = sr;
            envelope = 0.0f;
            setAttackRelease(1.0f, 100.0f);
        }
        
        void setAttackRelease(float attackMs, float releaseMs)
        {
            attackCoeff = 1.0f - std::exp(-1.0f / (attackMs * 0.001f * sampleRate));
            releaseCoeff = 1.0f - std::exp(-1.0f / (releaseMs * 0.001f * sampleRate));
        }
        
        float process(float input)
        {
            if (input > envelope)
                envelope += attackCoeff * (input - envelope);
            else
                envelope += releaseCoeff * (input - envelope);
            return envelope;
        }
        
    private:
        double sampleRate = 44100.0;
        float envelope = 0.0f;
        float attackCoeff = 0.01f;
        float releaseCoeff = 0.001f;
    };

    // Member variables
    double sampleRate = 44100.0;
    int numChannels = 2;
    int maxBlockSize = 512;
    
    std::vector<std::unique_ptr<juce::dsp::IIR::Filter<float>>> filters;
    float lastFreq[2] = { 1000.0f, 1000.0f };
    float lastRes[2] = { 1.0f, 1.0f };
    float driveGain = 1.0f;
    
    EnvelopeFollower envFollowerL, envFollowerR;
    
    float lfoPhase = 0.0f;
};
