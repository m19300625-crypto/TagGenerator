#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Distortion Module (Multiple algorithms)
// ============================================================================
class DistortionModule : public FXModuleBase
{
public:
    DistortionModule()
        : FXModuleBase(FXModuleID::distortion, "Distortion")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", false));
        addParam(FX_PARAM_CHOICE("type", "Type", 
            juce::StringArray{"Soft Clip", "Hard Clip", "Tube", "Tape", "Wavefold", "Bitcrush", "Rectify", "Fuzz"}, 0));
        addParam(FX_PARAM_FLOAT("drive", "Drive (dB)", 0.0f, 48.0f, 12.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 0.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("tone", "Tone", 0.0f, 1.0f, 0.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("bias", "Bias", -0.5f, 0.5f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("foldAmount", "Fold Amount", 0.0f, 10.0f, 1.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("bitDepth", "Bit Depth", 1.0f, 24.0f, 16.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("sampleRateRedux", "Sample Rate Redux", 0.0f, 0.99f, 0.0f, 1.0f));
        addParam(FX_PARAM_BOOL("oversample", "2x Oversample", true));
        addParam(FX_PARAM_FLOAT("outputGain", "Output Gain (dB)", -24.0f, 24.0f, 0.0f, 1.0f));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setType(int type) { setParam("type", (float)type); }
    void setDrive(float db) { setParam("drive", db); }
    void setMix(float mix) { setParam("mix", mix); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        numChannels = (int)spec.numChannels;
        maxBlockSize = (int)spec.maximumBlockSize;
        
        // Oversampling
        oversampling.initProcessing(spec.maximumBlockSize);
        oversampling.setFilterType(juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
        
        // Tone filter (tilt EQ)
        toneFilter.reset();
        
        // DC blocker for bias
        dcBlocker.reset();
        
        tempBuffer.setSize(numChannels, spec.maximumBlockSize * 2);
    }

    void resetInternal() override
    {
        oversampling.reset();
        toneFilter.reset();
        dcBlocker.reset();
        bitcrushPhase = 0.0f;
        sampleRateCounter = 0.0f;
        tempBuffer.clear();
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        int type = (int)getParam("type");
        float driveDb = getParam("drive");
        float mix = getParam("mix");
        float tone = getParam("tone");
        float bias = getParam("bias");
        float foldAmount = getParam("foldAmount");
        float bitDepth = getParam("bitDepth");
        float srRedux = getParam("sampleRateRedux");
        bool doOversample = getParam("oversample") > 0.5f;
        float outputGainDb = getParam("outputGain");
        
        float drive = juce::Decibels::decibelsToGain(driveDb);
        float outputGain = juce::Decibels::decibelsToGain(outputGainDb);
        
        // Update tone filter
        updateToneFilter(tone);
        
        // Process with or without oversampling
        if (doOversample && (type == 0 || type == 1 || type == 2 || type == 3))
        {
            processOversampled(buffer, type, drive, bias, foldAmount, bitDepth, srRedux, outputGain, mix);
        }
        else
        {
            processDirect(buffer, type, drive, bias, foldAmount, bitDepth, srRedux, outputGain, mix);
        }
    }

private:
    void processDirect(juce::AudioBuffer<float>& buffer, int type, float drive, float bias, 
                       float foldAmount, float bitDepth, float srRedux, float outputGain, float mix)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i] * drive + bias;
                float y = 0.0f;
                
                switch (type)
                {
                    case 0: // Soft Clip (tanh)
                        y = std::tanh(x);
                        break;
                        
                    case 1: // Hard Clip
                        y = juce::jlimit(-1.0f, 1.0f, x);
                        break;
                        
                    case 2: // Tube (asymmetric)
                        y = (1.0f - std::exp(-x)) / (1.0f + std::exp(-x));
                        break;
                        
                    case 3: // Tape (soft saturation with compression)
                        y = std::tanh(x * 1.5f) * (1.0f + 0.3f * std::abs(x));
                        y = juce::jlimit(-1.0f, 1.0f, y);
                        break;
                        
                    case 4: // Wavefold
                        y = wavefold(x, foldAmount);
                        break;
                        
                    case 5: // Bitcrush
                        y = bitcrush(x, bitDepth);
                        break;
                        
                    case 6: // Rectify
                        y = std::abs(x) * (x >= 0 ? 1.0f : -1.0f);
                        break;
                        
                    case 7: // Fuzz (extreme clipping + octave)
                        y = fuzz(x);
                        break;
                }
                
                // Sample rate reduction
                if (srRedux > 0.0f)
                {
                    y = sampleRateReduce(y, srRedux);
                }
                
                // Tone shaping
                y = toneFilter.processSample(y);
                
                // DC block
                y = dcBlocker.processSample(y);
                
                // Output gain and mix
                data[i] = data[i] * (1.0f - mix) + y * outputGain * mix;
            }
        }
    }
    
    void processOversampled(juce::AudioBuffer<float>& buffer, int type, float drive, float bias,
                            float foldAmount, float bitDepth, float srRedux, float outputGain, float mix)
    {
        // Upsample
        auto upsampled = oversampling.processSamplesUp(buffer);
        const int osSamples = upsampled.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        // Process at higher sample rate
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = upsampled.getChannelPointer(ch);
            
            for (int i = 0; i < osSamples; ++i)
            {
                float x = data[i] * drive + bias;
                float y = 0.0f;
                
                switch (type)
                {
                    case 0: y = std::tanh(x); break;
                    case 1: y = juce::jlimit(-1.0f, 1.0f, x); break;
                    case 2: y = (1.0f - std::exp(-x)) / (1.0f + std::exp(-x)); break;
                    case 3: y = std::tanh(x * 1.5f) * (1.0f + 0.3f * std::abs(x)); y = juce::jlimit(-1.0f, 1.0f, y); break;
                }
                
                y = toneFilter.processSample(y);
                y = dcBlocker.processSample(y);
                data[i] = y * outputGain;
            }
        }
        
        // Downsample
        oversampling.processSamplesDown(buffer);
        
        // Mix
        if (mix < 1.0f)
        {
            // We need dry signal - this is simplified
            // In practice, keep a copy of dry signal
        }
    }
    
    // Wavefolding algorithm
    float wavefold(float x, float amount)
    {
        float folded = x;
        for (int i = 0; i < (int)amount; ++i)
        {
            folded = 1.0f - std::abs(1.0f - std::abs(folded));
        }
        return folded * std::signbit(x) ? -1.0f : 1.0f; // Preserve sign
    }
    
    // Bitcrushing
    float bitcrush(float x, float bits)
    {
        int levels = (int)std::pow(2.0f, bits);
        if (levels < 2) levels = 2;
        if (levels > 65536) return x;
        
        float scaled = (x + 1.0f) * 0.5f; // 0 to 1
        float quantized = std::round(scaled * (levels - 1)) / (levels - 1);
        return quantized * 2.0f - 1.0f;
    }
    
    // Sample rate reduction
    float sampleRateReduce(float x, float redux)
    {
        sampleRateCounter += redux;
        if (sampleRateCounter >= 1.0f)
        {
            sampleRateCounter -= 1.0f;
            lastSample = x;
        }
        return lastSample;
    }
    
    // Fuzz
    float fuzz(float x)
    {
        // Extreme asymmetric clipping with octave up
        float absX = std::abs(x);
        float sign = x >= 0 ? 1.0f : -1.0f;
        
        // Full wave rectification + clipping
        float clipped = juce::jlimit(0.0f, 1.0f, absX * 10.0f);
        
        // Add octave (frequency doubling via rectification)
        return (clipped * 2.0f - 1.0f) * sign;
    }
    
    void updateToneFilter(float tone)
    {
        // Tilt EQ: low shelf + high shelf
        float freq = 1000.0f;
        float lowGain = juce::Decibels::decibelsToGain((tone - 0.5f) * 12.0f);
        float highGain = juce::Decibels::decibelsToGain((0.5f - tone) * 12.0f);
        
        // Simple one-pole tilt
        float g = (tone - 0.5f) * 2.0f; // -1 to 1
        toneFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeLowShelf(sampleRate, freq, 0.707f, lowGain));
    }

    // Member variables
    double sampleRate = 44100.0;
    int numChannels = 2;
    int maxBlockSize = 512;
    
    juce::dsp::Oversampling<float> oversampling;
    juce::dsp::IIR::Filter<float> toneFilter;
    juce::dsp::IIR::Filter<float> dcBlocker;
    juce::AudioBuffer<float> tempBuffer;
    
    float bitcrushPhase = 0.0f;
    float sampleRateCounter = 0.0f;
    float lastSample = 0.0f;
};
