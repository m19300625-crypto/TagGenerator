#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Delay Module (Multi-tap, tempo-synced, with feedback filtering)
// ============================================================================
class DelayModule : public FXModuleBase
{
public:
    DelayModule()
        : FXModuleBase(FXModuleID::delay, "Delay")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", false));
        addParam(FX_PARAM_FLOAT("time", "Time (ms)", 1.0f, 4000.0f, 375.0f, 1.0f));
        addParam(FX_PARAM_BOOL("sync", "Tempo Sync", false));
        addParam(FX_PARAM_CHOICE("syncNote", "Sync Note", 
            juce::StringArray{"1/64", "1/32", "1/16T", "1/32.", "1/16", "1/8T", "1/16.", "1/8", "1/4T", "1/8.", "1/4", "1/2T", "1/4.", "1/2", "1/1"}, 10));
        addParam(FX_PARAM_FLOAT("feedback", "Feedback", 0.0f, 0.95f, 0.3f, 1.0f));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 0.3f, 1.0f));
        addParam(FX_PARAM_FLOAT("pan", "Pan", -1.0f, 1.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("width", "Width", 0.0f, 1.0f, 0.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("lowCut", "Low Cut (Hz)", 20.0f, 1000.0f, 200.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("highCut", "High Cut (Hz)", 1000.0f, 20000.0f, 8000.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("modRate", "Mod Rate (Hz)", 0.01f, 10.0f, 0.5f, 0.3f));
        addParam(FX_PARAM_FLOAT("modDepth", "Mod Depth", 0.0f, 1.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_CHOICE("mode", "Mode", 
            juce::StringArray{"Mono", "Stereo", "Ping Pong", "Multi-Tap", "Reverse"}, 1));
        addParam(FX_PARAM_INT("taps", "Taps", 1, 8, 3));
        addParam(FX_PARAM_FLOAT("tapSpread", "Tap Spread", 0.0f, 1.0f, 0.3f, 1.0f));
        addParam(FX_PARAM_FLOAT("ducking", "Ducking", 0.0f, 1.0f, 0.0f, 1.0f));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setTime(float ms) { setParam("time", ms); }
    void setFeedback(float fb) { setParam("feedback", fb); }
    void setMix(float mix) { setParam("mix", mix); }
    void setSync(bool sync) { setParam("sync", sync ? 1.0f : 0.0f); }
    void setSampleRate(double sr) { sampleRate = sr; updateDelayBufferSize(); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        numChannels = (int)spec.numChannels;
        maxBlockSize = (int)spec.maximumBlockSize;
        
        updateDelayBufferSize();
        
        // Initialize filters
        lowCutFilter.reset();
        highCutFilter.reset();
        
        // Modulation LFOs
        lfoPhase = 0.0f;
        
        // Ducking envelope
        duckingEnv = 1.0f;
        
        // Reverse buffer
        reverseBuffer.setSize(numChannels, maxDelaySamples);
        reverseBuffer.clear();
        reverseWritePos = 0;
    }

    void resetInternal() override
    {
        delayBuffer.clear();
        writePos = 0;
        for (auto& tap : tapBuffers) tap.clear();
        lowCutFilter.reset();
        highCutFilter.reset();
        lfoPhase = 0.0f;
        duckingEnv = 1.0f;
        reverseBuffer.clear();
        reverseWritePos = 0;
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        bool sync = getParam("sync") > 0.5f;
        float timeMs = sync ? getSyncedTimeMs() : getParam("time");
        float feedback = getParam("feedback");
        float mix = getParam("mix");
        float pan = getParam("pan");
        float width = getParam("width");
        float lowCut = getParam("lowCut");
        float highCut = getParam("highCut");
        float modRate = getParam("modRate");
        float modDepth = getParam("modDepth");
        int mode = (int)getParam("mode");
        int taps = (int)getParam("taps");
        float tapSpread = getParam("tapSpread");
        float ducking = getParam("ducking");
        
        // Update filters
        updateFilters(lowCut, highCut);
        
        // Process based on mode
        switch (mode)
        {
            case 0: // Mono
                processMono(buffer, timeMs, feedback, mix, modRate, modDepth, ducking);
                break;
            case 1: // Stereo
                processStereo(buffer, timeMs, feedback, mix, pan, width, modRate, modDepth, ducking);
                break;
            case 2: // Ping Pong
                processPingPong(buffer, timeMs, feedback, mix, modRate, modDepth, ducking);
                break;
            case 3: // Multi-Tap
                processMultiTap(buffer, timeMs, feedback, mix, taps, tapSpread, modRate, modDepth, ducking);
                break;
            case 4: // Reverse
                processReverse(buffer, timeMs, feedback, mix, ducking);
                break;
        }
    }

private:
    float getSyncedTimeMs()
    {
        // In a real plugin, this would come from host tempo
        // For now, use a default 120 BPM
        double bpm = 120.0;
        int noteIndex = (int)getParam("syncNote");
        static const float noteValues[] = {
            1.0f/64, 1.0f/32, 1.0f/16*2.0f/3.0f, 1.0f/32*1.5f, 1.0f/16,
            1.0f/8*2.0f/3.0f, 1.0f/16*1.5f, 1.0f/8, 1.0f/4*2.0f/3.0f,
            1.0f/8*1.5f, 1.0f/4, 1.0f/2*2.0f/3.0f, 1.0f/4*1.5f, 1.0f/2, 1.0f
        };
        float beats = noteValues[juce::jlimit(0, 14, noteIndex)];
        return (float)(60000.0 / bpm * beats);
    }
    
    void updateDelayBufferSize()
    {
        maxDelaySamples = (int)(sampleRate * 4.0); // 4 seconds max
        delayBuffer.setSize(numChannels, maxDelaySamples);
        delayBuffer.clear();
        
        tapBuffers.clear();
        for (int i = 0; i < 8; ++i)
        {
            tapBuffers.emplace_back();
            tapBuffers.back().setSize(numChannels, maxDelaySamples);
            tapBuffers.back().clear();
        }
    }
    
    void updateFilters(float lowCut, float highCut)
    {
        lowCutFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, lowCut, 0.707f));
        highCutFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeLowPass(sampleRate, highCut, 0.707f));
    }
    
    // Linear interpolation for fractional delay
    float readInterpolated(const juce::AudioBuffer<float>& buf, int ch, float pos)
    {
        int intPos = (int)pos;
        float frac = pos - intPos;
        int size = buf.getNumSamples();
        
        int idx0 = (intPos % size + size) % size;
        int idx1 = (idx0 + 1) % size;
        
        float s0 = buf.getSample(ch, idx0);
        float s1 = buf.getSample(ch, idx1);
        
        return s0 + frac * (s1 - s0);
    }
    
    void writeSample(juce::AudioBuffer<float>& buf, int ch, int pos, float value)
    {
        int size = buf.getNumSamples();
        int idx = (pos % size + size) % size;
        buf.setSample(ch, idx, value);
    }
    
    void processMono(juce::AudioBuffer<float>& buffer, float timeMs, float feedback, float mix,
                     float modRate, float modDepth, float ducking)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        float delaySamples = timeMs * 0.001f * sampleRate;
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            
            for (int i = 0; i < numSamples; ++i)
            {
                // Modulation
                float mod = 0.0f;
                if (modDepth > 0.0f)
                {
                    mod = std::sin(lfoPhase) * modDepth * delaySamples * 0.01f;
                    lfoPhase += modRate * 2.0f * juce::MathConstants<float>::pi / sampleRate;
                    if (lfoPhase > 2.0f * juce::MathConstants<float>::pi) lfoPhase -= 2.0f * juce::MathConstants<float>::pi;
                }
                
                float readPos = writePos - delaySamples + mod;
                float delayed = readInterpolated(delayBuffer, ch, readPos);
                
                // Feedback with filtering
                float fbSignal = delayed * feedback;
                fbSignal = lowCutFilter.processSample(fbSignal);
                fbSignal = highCutFilter.processSample(fbSignal);
                
                // Ducking
                if (ducking > 0.0f)
                {
                    float inputLevel = std::abs(data[i]);
                    duckingEnv = duckingEnv * 0.999f + inputLevel * 0.001f;
                    fbSignal *= 1.0f - ducking * duckingEnv;
                }
                
                // Write to delay buffer
                float writeVal = data[i] + fbSignal;
                writeSample(delayBuffer, ch, writePos, writeVal);
                
                // Output mix
                data[i] = data[i] * (1.0f - mix) + delayed * mix;
                
                writePos = (writePos + 1) % maxDelaySamples;
            }
        }
    }
    
    void processStereo(juce::AudioBuffer<float>& buffer, float timeMs, float feedback, float mix,
                       float pan, float width, float modRate, float modDepth, float ducking)
    {
        const int numSamples = buffer.getNumSamples();
        float delaySamples = timeMs * 0.001f * sampleRate;
        float spread = delaySamples * width * 0.5f;
        
        for (int i = 0; i < numSamples; ++i)
        {
            float mod = 0.0f;
            if (modDepth > 0.0f)
            {
                mod = std::sin(lfoPhase) * modDepth * delaySamples * 0.01f;
                lfoPhase += modRate * 2.0f * juce::MathConstants<float>::pi / sampleRate;
            }
            
            // Left channel
            float readPosL = writePos - delaySamples - spread + mod;
            float delayedL = readInterpolated(delayBuffer, 0, readPosL);
            
            // Right channel
            float readPosR = writePos - delaySamples + spread - mod;
            float delayedR = readInterpolated(delayBuffer, 1, readPosR);
            
            // Cross-feedback for stereo width
            float fbL = (delayedL + delayedR * 0.3f) * feedback;
            float fbR = (delayedR + delayedL * 0.3f) * feedback;
            
            fbL = highCutFilter.processSample(lowCutFilter.processSample(fbL));
            fbR = highCutFilter.processSample(lowCutFilter.processSample(fbR));
            
            float inL = buffer.getSample(0, i);
            float inR = buffer.getSample(1, i);
            
            writeSample(delayBuffer, 0, writePos, inL + fbL);
            writeSample(delayBuffer, 1, writePos, inR + fbR);
            
            buffer.setSample(0, i, inL * (1.0f - mix) + delayedL * mix);
            buffer.setSample(1, i, inR * (1.0f - mix) + delayedR * mix);
            
            writePos = (writePos + 1) % maxDelaySamples;
        }
    }
    
    void processPingPong(juce::AudioBuffer<float>& buffer, float timeMs, float feedback, float mix,
                         float modRate, float modDepth, float ducking)
    {
        const int numSamples = buffer.getNumSamples();
        float delaySamples = timeMs * 0.001f * sampleRate;
        
        for (int i = 0; i < numSamples; ++i)
        {
            float mod = 0.0f;
            if (modDepth > 0.0f)
            {
                mod = std::sin(lfoPhase) * modDepth * delaySamples * 0.01f;
                lfoPhase += modRate * 2.0f * juce::MathConstants<float>::pi / sampleRate;
            }
            
            float inL = buffer.getSample(0, i);
            float inR = buffer.getSample(1, i);
            
            // Read from opposite channels
            float readPos = writePos - delaySamples + mod;
            float delayedL = readInterpolated(delayBuffer, 1, readPos); // Right to left
            float delayedR = readInterpolated(delayBuffer, 0, readPos); // Left to right
            
            float fb = (delayedL + delayedR) * feedback * 0.5f;
            fb = highCutFilter.processSample(lowCutFilter.processSample(fb));
            
            writeSample(delayBuffer, 0, writePos, inL + fb);
            writeSample(delayBuffer, 1, writePos, inR + fb);
            
            buffer.setSample(0, i, inL * (1.0f - mix) + delayedL * mix);
            buffer.setSample(1, i, inR * (1.0f - mix) + delayedR * mix);
            
            writePos = (writePos + 1) % maxDelaySamples;
        }
    }
    
    void processMultiTap(juce::AudioBuffer<float>& buffer, float timeMs, float feedback, float mix,
                         int taps, float tapSpread, float modRate, float modDepth, float ducking)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        float baseDelay = timeMs * 0.001f * sampleRate;
        
        // Calculate tap delays
        float tapDelays[8];
        for (int t = 0; t < taps; ++t)
        {
            tapDelays[t] = baseDelay * (1.0f + t * tapSpread * 0.5f);
        }
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            
            for (int i = 0; i < numSamples; ++i)
            {
                float mod = 0.0f;
                if (modDepth > 0.0f)
                {
                    mod = std::sin(lfoPhase) * modDepth * baseDelay * 0.01f;
                    lfoPhase += modRate * 2.0f * juce::MathConstants<float>::pi / sampleRate;
                }
                
                float sum = 0.0f;
                for (int t = 0; t < taps; ++t)
                {
                    float readPos = writePos - tapDelays[t] + mod;
                    float tapGain = 1.0f / (t + 1); // Decay per tap
                    sum += readInterpolated(delayBuffer, ch, readPos) * tapGain;
                }
                
                float fb = sum * feedback / taps;
                fb = highCutFilter.processSample(lowCutFilter.processSample(fb));
                
                float in = data[i];
                writeSample(delayBuffer, ch, writePos, in + fb);
                
                data[i] = in * (1.0f - mix) + sum * mix;
                
                writePos = (writePos + 1) % maxDelaySamples;
            }
        }
    }
    
    void processReverse(juce::AudioBuffer<float>& buffer, float timeMs, float feedback, float mix,
                        float ducking)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        int delaySamples = (int)(timeMs * 0.001f * sampleRate);
        delaySamples = juce::jlimit(1, maxDelaySamples - 1, delaySamples);
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            float* out = buffer.getWritePointer(ch);
            
            for (int i = 0; i < numSamples; ++i)
            {
                // Write to reverse buffer
                writeSample(reverseBuffer, ch, reverseWritePos, in[i]);
                
                // Read backwards
                int readPos = reverseWritePos - delaySamples;
                if (readPos < 0) readPos += maxDelaySamples;
                
                float delayed = reverseBuffer.getSample(ch, readPos);
                
                // Feedback
                float fb = delayed * feedback;
                fb = highCutFilter.processSample(lowCutFilter.processSample(fb));
                
                // Write feedback to delay buffer for next cycle
                writeSample(delayBuffer, ch, writePos, fb);
                
                out[i] = in[i] * (1.0f - mix) + delayed * mix;
                
                reverseWritePos = (reverseWritePos + 1) % maxDelaySamples;
                writePos = (writePos + 1) % maxDelaySamples;
            }
        }
    }

    // Member variables
    double sampleRate = 44100.0;
    int numChannels = 2;
    int maxBlockSize = 512;
    int maxDelaySamples = 44100 * 4;
    int writePos = 0;
    int reverseWritePos = 0;
    
    juce::AudioBuffer<float> delayBuffer;
    std::vector<juce::AudioBuffer<float>> tapBuffers;
    juce::AudioBuffer<float> reverseBuffer;
    
    juce::dsp::IIR::Filter<float> lowCutFilter;
    juce::dsp::IIR::Filter<float> highCutFilter;
    
    float lfoPhase = 0.0f;
    float duckingEnv = 1.0f;
};
