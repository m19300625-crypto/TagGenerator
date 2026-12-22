#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Reverb Module (Algorithmic reverb with multiple algorithms)
// ============================================================================
class ReverbModule : public FXModuleBase
{
public:
    ReverbModule()
        : FXModuleBase(FXModuleID::reverb, "Reverb")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", true));
        addParam(FX_PARAM_CHOICE("algorithm", "Algorithm",
            juce::StringArray{"Plate", "Hall", "Room", "Chamber", "Spring", "Shimmer", "Nonlinear", "Reverse"}, 0));
        addParam(FX_PARAM_FLOAT("roomSize", "Room Size", 0.0f, 1.0f, 0.6f, 1.0f));
        addParam(FX_PARAM_FLOAT("damping", "Damping", 0.0f, 1.0f, 0.4f, 1.0f));
        addParam(FX_PARAM_FLOAT("width", "Width", 0.0f, 1.0f, 0.8f, 1.0f));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 0.4f, 1.0f));
        addParam(FX_PARAM_FLOAT("preDelay", "Pre-Delay (ms)", 0.0f, 200.0f, 20.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("decay", "Decay (s)", 0.1f, 20.0f, 2.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("earlyLevel", "Early Level", -40.0f, 6.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("lateLevel", "Late Level", -40.0f, 6.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("lowCut", "Low Cut (Hz)", 20.0f, 1000.0f, 150.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("highCut", "High Cut (Hz)", 1000.0f, 20000.0f, 6000.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("modRate", "Mod Rate (Hz)", 0.0f, 2.0f, 0.1f, 1.0f));
        addParam(FX_PARAM_FLOAT("modDepth", "Mod Depth", 0.0f, 1.0f, 0.1f, 1.0f));
        addParam(FX_PARAM_FLOAT("freeze", "Freeze", 0.0f, 1.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_BOOL("tempoSync", "Tempo Sync Pre-Delay", false));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setRoomSize(float size) { setParam("roomSize", size); updateReverbParams(); }
    void setDamping(float damp) { setParam("damping", damp); updateReverbParams(); }
    void setWidth(float width) { setParam("width", width); updateReverbParams(); }
    void setMix(float mix) { setParam("mix", mix); updateReverbParams(); }
    void setPreDelay(float ms) { setParam("preDelay", ms); updateReverbParams(); }
    void setDecay(float sec) { setParam("decay", sec); updateReverbParams(); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        numChannels = (int)spec.numChannels;
        maxBlockSize = (int)spec.maximumBlockSize;
        
        // Initialize JUCE reverb
        reverb.setSampleRate(sampleRate);
        updateReverbParams();
        
        // Pre-delay buffers
        preDelayBuffer.setSize(numChannels, (int)(sampleRate * 0.2f)); // 200ms max
        preDelayBuffer.clear();
        preDelayPos = 0;
        
        // Modulation LFOs
        modPhaseL = 0.0f;
        modPhaseR = 0.0f;
        
        // Freeze buffer
        freezeBuffer.setSize(numChannels, maxBlockSize * 10);
        freezeBuffer.clear();
        freezePos = 0;
        freezeActive = false;
        
        // EQ filters
        lowCutFilter.reset();
        highCutFilter.reset();
        
        // Nonlinear/reverse specific
        nonlinearState = 0.0f;
        reverseBuffer.setSize(numChannels, (int)(sampleRate * 2.0f));
        reverseBuffer.clear();
        reverseWritePos = 0;
    }

    void resetInternal() override
    {
        reverb.reset();
        preDelayBuffer.clear();
        preDelayPos = 0;
        modPhaseL = 0.0f;
        modPhaseR = 0.0f;
        freezeBuffer.clear();
        freezePos = 0;
        freezeActive = false;
        lowCutFilter.reset();
        highCutFilter.reset();
        nonlinearState = 0.0f;
        reverseBuffer.clear();
        reverseWritePos = 0;
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        int algorithm = (int)getParam("algorithm");
        float mix = getParam("mix");
        float freezeAmt = getParam("freeze");
        bool tempoSync = getParam("tempoSync") > 0.5f;
        
        // Update freeze state
        if (freezeAmt > 0.5f && !freezeActive)
        {
            activateFreeze(buffer);
        }
        else if (freezeAmt <= 0.5f && freezeActive)
        {
            deactivateFreeze();
        }
        
        // Update filters
        lowCutFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, getParam("lowCut"), 0.707f));
        highCutFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, getParam("highCut"), 0.707f));
        
        // Process based on algorithm
        switch (algorithm)
        {
            case 0: // Plate
            case 1: // Hall
            case 2: // Room
            case 3: // Chamber
                processStandardReverb(buffer, algorithm, mix);
                break;
            case 4: // Spring
                processSpringReverb(buffer, mix);
                break;
            case 5: // Shimmer
                processShimmerReverb(buffer, mix);
                break;
            case 6: // Nonlinear
                processNonlinearReverb(buffer, mix);
                break;
            case 7: // Reverse
                processReverseReverb(buffer, mix);
                break;
        }
    }

private:
    void updateReverbParams()
    {
        juce::Reverb::Parameters params;
        params.roomSize = getParam("roomSize");
        params.damping = getParam("damping");
        params.width = getParam("width");
        params.wetLevel = getParam("mix");
        params.dryLevel = 1.0f - getParam("mix");
        
        float preDelayMs = getParam("preDelay");
        if (getParam("tempoSync") > 0.5f)
        {
            // Sync to tempo (simplified - would use host tempo in real impl)
            double bpm = 120.0;
            preDelayMs = (float)(60000.0 / bpm * 0.25); // 1/16 note
        }
        params.preDelay = preDelayMs * 0.001f * sampleRate;
        
        reverb.setParameters(params);
    }
    
    void activateFreeze(juce::AudioBuffer<float>& buffer)
    {
        freezeActive = true;
        freezePos = 0;
        // Capture current reverb tail
        // In practice, you'd need to let reverb ring out first
    }
    
    void deactivateFreeze()
    {
        freezeActive = false;
    }
    
    void processStandardReverb(juce::AudioBuffer<float>& buffer, int algorithm, float mix)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        // Apply pre-delay
        applyPreDelay(buffer);
        
        // Apply input EQ
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                data[i] = highCutFilter.processSample(lowCutFilter.processSample(data[i]));
            }
        }
        
        // Process through JUCE reverb
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        reverb.process(context);
        
        // Apply modulation to reverb tail (subtle pitch modulation)
        if (getParam("modDepth") > 0.0f)
        {
            applyModulation(buffer);
        }
        
        // Freeze handling
        if (freezeActive)
        {
            processFreeze(buffer, mix);
        }
    }
    
    void applyPreDelay(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        int preDelaySamples = (int)(reverb.getParameters().preDelay);
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float delayed = preDelayBuffer.getSample(ch, preDelayPos);
                preDelayBuffer.setSample(ch, preDelayPos, data[i]);
                data[i] = delayed;
            }
            preDelayPos = (preDelayPos + numSamples) % preDelayBuffer.getNumSamples();
        }
    }
    
    void applyModulation(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        float modRate = getParam("modRate");
        float modDepth = getParam("modDepth");
        
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            float& phase = (ch == 0) ? modPhaseL : modPhaseR;
            
            for (int i = 0; i < numSamples; ++i)
            {
                float mod = std::sin(phase) * modDepth * 0.001f; // Small pitch shift
                // Simplified: just amplitude modulation for now
                data[i] *= 1.0f + mod * 0.1f;
                phase += modRate * 2.0f * juce::MathConstants<float>::pi / sampleRate;
            }
        }
    }
    
    void processFreeze(juce::AudioBuffer<float>& buffer, float mix)
    {
        // Crossfade into frozen buffer
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float frozen = freezeBuffer.getSample(ch, freezePos);
                data[i] = data[i] * (1.0f - mix) + frozen * mix;
                freezePos = (freezePos + 1) % freezeBuffer.getNumSamples();
            }
        }
    }
    
    void processSpringReverb(juce::AudioBuffer<float>& buffer, float mix)
    {
        // Spring reverb: series of short delays with feedback
        // Simplified implementation using JUCE reverb with specific params
        juce::Reverb::Parameters springParams;
        springParams.roomSize = 0.3f;
        springParams.damping = 0.7f;
        springParams.width = 0.5f;
        springParams.wetLevel = mix;
        springParams.dryLevel = 1.0f - mix;
        springParams.preDelay = 5.0f * 0.001f * sampleRate;
        reverb.setParameters(springParams);
        
        processStandardReverb(buffer, 0, mix);
        
        // Add characteristic "boing" - comb filter
        applyCombFilter(buffer, 0.030f, 0.7f); // 30ms delay
    }
    
    void processShimmerReverb(juce::AudioBuffer<float>& buffer, float mix)
    {
        // Shimmer: reverb + pitch shift up an octave in feedback loop
        // Simplified: use standard reverb + pitch-shifted feedback
        processStandardReverb(buffer, 1, mix * 0.7f);
        
        // Add octave-up component (simplified - would need pitch shifter in feedback)
        // For now, just add a subtle high-frequency shimmer
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                // Add subtle high harmonic content
                data[i] += std::sin(i * 2.0f * juce::MathConstants<float>::pi * 2.0f / numSamples) * 0.01f;
            }
        }
    }
    
    void processNonlinearReverb(juce::AudioBuffer<float>& buffer, float mix)
    {
        // Nonlinear/Gated reverb: heavy compression on reverb tail
        processStandardReverb(buffer, 2, mix);
        
        // Apply heavy compression/limiting to create "gated" effect
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            float env = nonlinearState;
            
            for (int i = 0; i < numSamples; ++i)
            {
                float input = data[i];
                float absIn = std::abs(input);
                
                // Fast attack, slow release envelope
                if (absIn > env)
                    env += (absIn - env) * 0.1f;
                else
                    env += (absIn - env) * 0.001f;
                
                // Nonlinear gain reduction
                float gain = 1.0f / (1.0f + env * 10.0f);
                data[i] = input * gain * 2.0f; // Makeup gain
            }
        }
        nonlinearState = env;
    }
    
    void processReverseReverb(juce::AudioBuffer<float>& buffer, float mix)
    {
        // Reverse reverb: capture input, reverse, apply reverb
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        int maxRevSamples = reverseBuffer.getNumSamples();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            float* out = buffer.getWritePointer(ch);
            
            for (int i = 0; i < numSamples; ++i)
            {
                // Write to reverse buffer
                reverseBuffer.setSample(ch, reverseWritePos, in[i]);
                
                // Read backwards for reverse effect
                int readPos = reverseWritePos - maxRevSamples / 2;
                if (readPos < 0) readPos += maxRevSamples;
                
                float revSignal = reverseBuffer.getSample(ch, readPos);
                
                // Apply reverb to reversed signal
                // (Simplified - just mix with some delay)
                out[i] = in[i] * (1.0f - mix) + revSignal * mix * 0.5f;
                
                reverseWritePos = (reverseWritePos + 1) % maxRevSamples;
            }
        }
    }
    
    void applyCombFilter(juce::AudioBuffer<float>& buffer, float delaySec, float feedback)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        int delaySamples = (int)(delaySec * sampleRate);
        
        static thread_local std::vector<juce::AudioBuffer<float>> combBuffers;
        if (combBuffers.size() != numChannels)
        {
            combBuffers.resize(numChannels);
            for (int ch = 0; ch < numChannels; ++ch)
            {
                combBuffers[ch].setSize(1, delaySamples);
                combBuffers[ch].clear();
            }
        }
        
        static thread_local std::vector<int> combPos(numChannels, 0);
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            auto& combBuf = combBuffers[ch];
            int& pos = combPos[ch];
            
            for (int i = 0; i < numSamples; ++i)
            {
                float delayed = combBuf.getSample(0, pos);
                float input = data[i] + delayed * feedback;
                combBuf.setSample(0, pos, input);
                data[i] = delayed;
                pos = (pos + 1) % delaySamples;
            }
        }
    }

    // Member variables
    double sampleRate = 44100.0;
    int numChannels = 2;
    int maxBlockSize = 512;
    
    juce::Reverb reverb;
    juce::AudioBuffer<float> preDelayBuffer;
    int preDelayPos = 0;
    
    float modPhaseL = 0.0f;
    float modPhaseR = 0.0f;
    
    juce::AudioBuffer<float> freezeBuffer;
    int freezePos = 0;
    bool freezeActive = false;
    
    juce::dsp::IIR::Filter<float> lowCutFilter;
    juce::dsp::IIR::Filter<float> highCutFilter;
    
    // Nonlinear
    float nonlinearState = 0.0f;
    
    // Reverse
    juce::AudioBuffer<float> reverseBuffer;
    int reverseWritePos = 0;
};
