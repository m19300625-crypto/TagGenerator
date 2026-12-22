#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Formant Shift Module (using frequency warping)
// ============================================================================
class FormantShiftModule : public FXModuleBase
{
public:
    FormantShiftModule()
        : FXModuleBase(FXModuleID::formantShift, "Formant Shift")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", false));
        addParam(FX_PARAM_FLOAT("amount", "Amount", -1.0f, 1.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 1.0f, 1.0f));
        addParam(FX_PARAM_CHOICE("mode", "Mode", 
            juce::StringArray{"Vocal", "Creature", "Robot", "Alien"}, 0));
        addParam(FX_PARAM_FLOAT("gender", "Gender Factor", -1.0f, 1.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_BOOL("preservePitch", "Preserve Pitch", true));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setAmount(float amount) { setParam("amount", amount); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        // Initialize frequency warping filters
        warpers.clear();
        for (int ch = 0; ch < spec.numChannels; ++ch)
        {
            warpers.emplace_back(std::make_unique<FrequencyWarper>(spec.sampleRate));
        }
        
        // Pitch preservation (if needed)
        pitchShifters.clear();
        for (int ch = 0; ch < spec.numChannels; ++ch)
        {
            pitchShifters.emplace_back(std::make_unique<juce::dsp::Resampler>());
        }
        
        tempBuffer.setSize(spec.numChannels, spec.maximumBlockSize);
    }

    void resetInternal() override
    {
        for (auto& w : warpers) w->reset();
        for (auto& p : pitchShifters) p->reset();
        tempBuffer.clear();
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        float amount = getParam("amount");
        float mix = getParam("mix");
        int mode = (int)getParam("mode");
        float gender = getParam("gender");
        bool preservePitch = getParam("preservePitch") > 0.5f;
        
        if (std::abs(amount) < 0.001f) return;
        
        // Calculate warp factor
        // amount: -1 to 1, where negative = lower formants (more masculine)
        // positive = higher formants (more feminine)
        float warpFactor = 1.0f + amount * 0.5f; // 0.5 to 1.5 range
        warpFactor += gender * 0.15f; // Gender adds extra shift
        
        // Apply mode-specific adjustments
        switch (mode)
        {
            case 1: // Creature - more extreme
                warpFactor = 1.0f + amount * 0.8f;
                break;
            case 2: // Robot - metallic, use ring modulation instead
                processRobotMode(buffer, mix);
                return;
            case 3: // Alien - extreme + pitch
                warpFactor = 1.0f + amount * 1.2f;
                preservePitch = false;
                break;
        }
        
        // Process each channel
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            float* out = buffer.getWritePointer(ch);
            float* temp = tempBuffer.getWritePointer(ch);
            
            // Apply frequency warping
            warpers[ch]->process(in, temp, numSamples, warpFactor);
            
            if (preservePitch && std::abs(warpFactor - 1.0f) > 0.001f)
            {
                // Compensate pitch change caused by warping
                float pitchRatio = 1.0f / warpFactor;
                pitchShifters[ch]->setResamplingRatio(pitchRatio);
                
                juce::dsp::AudioBlock<float> inBlock(temp, 1, numSamples);
                juce::dsp::AudioBlock<float> outBlock(out, 1, numSamples);
                pitchShifters[ch]->process(inBlock, outBlock, numSamples);
                
                // Mix
                for (int i = 0; i < numSamples; ++i)
                {
                    out[i] = in[i] * (1.0f - mix) + out[i] * mix;
                }
            }
            else
            {
                // Direct mix
                for (int i = 0; i < numSamples; ++i)
                {
                    out[i] = in[i] * (1.0f - mix) + temp[i] * mix;
                }
            }
        }
    }

    void processRobotMode(juce::AudioBuffer<float>& buffer, float mix)
    {
        // Robot voice: ring modulation with sine wave
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        static float phase = 0.0f;
        float carrierFreq = 30.0f + getParam("amount") * 200.0f; // 30-230 Hz
        float phaseInc = carrierFreq * 2.0f * juce::MathConstants<float>::pi / sampleRate;
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float carrier = std::sin(phase);
                float modulated = data[i] * carrier;
                data[i] = data[i] * (1.0f - mix) + modulated * mix;
                phase += phaseInc;
                if (phase > 2.0f * juce::MathConstants<float>::pi) phase -= 2.0f * juce::MathConstants<float>::pi;
            }
        }
    }

private:
    // Frequency warper using allpass filter chain
    class FrequencyWarper
    {
    public:
        FrequencyWarper(double sr) : sampleRate(sr) {}
        
        void reset() 
        { 
            for (auto& f : filters) f.reset(); 
        }
        
        void process(const float* in, float* out, int numSamples, float warpFactor)
        {
            // Simple frequency warping using allpass filter interpolation
            // This is a simplified version - real implementation uses
            // warped FIR/IIR filters or phase vocoder
            
            if (std::abs(warpFactor - 1.0f) < 0.001f)
            {
                std::copy(in, in + numSamples, out);
                return;
            }
            
            // Use a chain of first-order allpass filters for warping
            // Number of filters determines quality
            const int numFilters = 8;
            ensureFilters(numFilters);
            
            // Calculate allpass coefficient from warp factor
            // This approximates bilinear transform warping
            float alpha = (warpFactor - 1.0f) / (warpFactor + 1.0f);
            alpha = juce::jlimit(-0.99f, 0.99f, alpha);
            
            for (int i = 0; i < numFilters; ++i)
            {
                filters[i].setCoefficients(juce::dsp::IIR::Coefficients<float>::makeFirstOrderAllpass(sampleRate, alpha));
            }
            
            // Process through filter chain
            std::copy(in, in + numSamples, out);
            
            for (int i = 0; i < numFilters; ++i)
            {
                juce::dsp::AudioBlock<float> block(out, 1, numSamples);
                juce::dsp::ProcessContextReplacing<float> context(block);
                filters[i].process(context);
            }
        }
        
    private:
        void ensureFilters(int n)
        {
            while ((int)filters.size() < n)
            {
                filters.emplace_back();
            }
        }
        
        double sampleRate;
        std::vector<juce::dsp::IIR::Filter<float>> filters;
    };

    std::vector<std::unique_ptr<FrequencyWarper>> warpers;
    std::vector<std::unique_ptr<juce::dsp::Resampler>> pitchShifters;
    juce::AudioBuffer<float> tempBuffer;
};
