#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Pitch Shift Module (using resampling + formant correction)
// ============================================================================
class PitchShiftModule : public FXModuleBase
{
public:
    PitchShiftModule()
        : FXModuleBase(FXModuleID::pitchShift, "Pitch Shift")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", true));
        addParam(FX_PARAM_FLOAT("semitones", "Semitones", -24.0f, 24.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("cents", "Fine Tune (cents)", -100.0f, 100.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_BOOL("formantPreserve", "Formant Preserve", true));
        addParam(FX_PARAM_FLOAT("formantAmount", "Formant Amount", 0.0f, 1.0f, 0.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 1.0f, 1.0f));
        addParam(FX_PARAM_CHOICE("mode", "Mode", 
            juce::StringArray{"High Quality", "Fast", "Creative"}, 0));
        addParam(FX_PARAM_FLOAT("latency", "Latency Comp", 0.0f, 100.0f, 0.0f, 1.0f));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setSemitones(float st) { setParam("semitones", st); }
    void setFormantPreserve(bool preserve) { setParam("formantPreserve", preserve ? 1.0f : 0.0f); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        // Initialize resamplers for each channel
        resamplers.clear();
        for (int ch = 0; ch < spec.numChannels; ++ch)
        {
            resamplers.emplace_back(std::make_unique<juce::dsp::Resampler>());
        }
        
        // Initialize pitch shift buffers
        pitchBuffer.setSize(spec.numChannels, spec.maximumBlockSize * 4);
        pitchBuffer.clear();
        
        // Formant correction filters
        formantFilters.clear();
        for (int ch = 0; ch < spec.numChannels; ++ch)
        {
            formantFilters.emplace_back(std::make_unique<juce::dsp::IIR::Filter<float>>());
        }
        
        updateResampleRatio();
    }

    void resetInternal() override
    {
        for (auto& r : resamplers) r->reset();
        pitchBuffer.clear();
        for (auto& f : formantFilters) f->reset();
        inputBuffer.clear();
        outputBuffer.clear();
        inputPos = 0;
        outputPos = 0;
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        // Get parameters
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        float semitones = getParam("semitones");
        float cents = getParam("cents");
        bool formantPreserve = getParam("formantPreserve") > 0.5f;
        float formantAmount = getParam("formantAmount");
        float mix = getParam("mix");
        int mode = (int)getParam("mode");
        
        // Calculate total pitch ratio
        float totalSemitones = semitones + cents / 100.0f;
        float pitchRatio = std::pow(2.0f, totalSemitones / 12.0f);
        
        if (std::abs(pitchRatio - 1.0f) < 0.001f && mix >= 1.0f)
            return; // No change needed
        
        // Update resample ratio if changed
        if (std::abs(pitchRatio - currentPitchRatio) > 0.001f)
        {
            currentPitchRatio = pitchRatio;
            updateResampleRatio();
        }
        
        // Ensure internal buffers are large enough
        if (inputBuffer.getNumSamples() < numSamples * 2)
        {
            inputBuffer.setSize(numChannels, numSamples * 4);
            outputBuffer.setSize(numChannels, numSamples * 4);
        }
        
        // Process each channel
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            float* out = buffer.getWritePointer(ch);
            
            // Copy input to ring buffer
            for (int i = 0; i < numSamples; ++i)
            {
                inputBuffer.setSample(ch, inputPos, in[i]);
                inputPos = (inputPos + 1) % inputBuffer.getNumSamples();
            }
            
            // Resample (pitch shift)
            int numOutputSamples = 0;
            auto* resampler = resamplers[ch].get();
            
            // Process in chunks
            const int chunkSize = 256;
            float tempIn[chunkSize];
            float tempOut[chunkSize];
            
            int processed = 0;
            while (processed < numSamples)
            {
                int thisChunk = juce::jmin(chunkSize, numSamples - processed);
                
                // Read from ring buffer
                for (int i = 0; i < thisChunk; ++i)
                {
                    int idx = (inputPos - numSamples + processed + i + inputBuffer.getNumSamples()) % inputBuffer.getNumSamples();
                    tempIn[i] = inputBuffer.getSample(ch, idx);
                }
                
                // Resample
                juce::dsp::AudioBlock<float> inBlock(tempIn, 1, thisChunk);
                juce::dsp::AudioBlock<float> outBlock(tempOut, 1, chunkSize);
                
                int outSamples = resampler->process(inBlock, outBlock, thisChunk);
                
                // Write to output ring buffer
                for (int i = 0; i < outSamples; ++i)
                {
                    outputBuffer.setSample(ch, outputPos, tempOut[i]);
                    outputPos = (outputPos + 1) % outputBuffer.getNumSamples();
                }
                
                processed += thisChunk;
            }
            
            // Formant correction if enabled
            if (formantPreserve)
            {
                applyFormantCorrection(ch, formantAmount);
            }
            
            // Read back and mix
            for (int i = 0; i < numSamples; ++i)
            {
                int idx = (outputPos - numSamples + i + outputBuffer.getNumSamples()) % outputBuffer.getNumSamples();
                float wet = outputBuffer.getSample(ch, idx);
                out[i] = out[i] * (1.0f - mix) + wet * mix;
            }
        }
    }

    void parameterChanged(int paramIndex) override
    {
        if (paramIndex == paramManager.findParameterIndex("semitones") ||
            paramIndex == paramManager.findParameterIndex("cents"))
        {
            updateResampleRatio();
        }
    }

private:
    void updateResampleRatio()
    {
        float semitones = getParam("semitones");
        float cents = getParam("cents");
        float totalSemitones = semitones + cents / 100.0f;
        currentPitchRatio = std::pow(2.0f, totalSemitones / 12.0f);
        
        // Resampler expects output/input ratio
        // For pitch up: we need to read slower (ratio < 1)
        // For pitch down: we need to read faster (ratio > 1)
        float resampleRatio = 1.0f / currentPitchRatio;
        
        for (auto& r : resamplers)
        {
            r->setResamplingRatio(resampleRatio);
        }
    }
    
    void applyFormantCorrection(int channel, float amount)
    {
        // Simple formant correction using a series of formant filters
        // This is a simplified approach - real formant preservation is more complex
        auto* filter = formantFilters[channel].get();
        
        if (amount > 0.0f)
        {
            // Apply formant shifting opposite to pitch shift to preserve formants
            float shiftRatio = 1.0f / currentPitchRatio;
            
            // Create formant filter (approximate)
            // Using a simple peak filter at typical formant frequencies
            static const float formantFreqs[] = { 700, 1220, 2600, 3010 }; // F1-F4 approx
            static const float formantBW[] = { 100, 150, 200, 250 };
            
            // For simplicity, apply a single adaptive filter
            float centerFreq = 1000.0f * shiftRatio;
            centerFreq = juce::jlimit(200.0f, 8000.0f, centerFreq);
            
            *filter = juce::dsp::IIR::Coefficients<float>::makePeakFilter(
                sampleRate, centerFreq, 1.0f, amount * 6.0f);
        }
        else
        {
            filter->reset();
        }
        
        // Process output buffer through filter
        juce::dsp::AudioBlock<float> block(outputBuffer.getArrayOfWritePointers(), 
                                           outputBuffer.getNumChannels(), 
                                           outputBuffer.getNumSamples());
        juce::dsp::ProcessContextReplacing<float> context(block);
        filter->process(context);
    }

    // Member variables
    std::vector<std::unique_ptr<juce::dsp::Resampler>> resamplers;
    juce::AudioBuffer<float> inputBuffer;
    juce::AudioBuffer<float> outputBuffer;
    juce::AudioBuffer<float> pitchBuffer;
    std::vector<std::unique_ptr<juce::dsp::IIR::Filter<float>>> formantFilters;
    
    int inputPos = 0;
    int outputPos = 0;
    float currentPitchRatio = 1.0f;
};
