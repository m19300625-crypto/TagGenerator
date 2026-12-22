#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Vocoder Module (Channel Vocoder with multiple carriers)
// ============================================================================
class VocoderModule : public FXModuleBase
{
public:
    VocoderModule()
        : FXModuleBase(FXModuleID::vocoder, "Vocoder")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", false));
        addParam(FX_PARAM_INT("bands", "Bands", 8, 32, 16));
        addParam(FX_PARAM_CHOICE("carrier", "Carrier", 
            juce::StringArray{"White Noise", "Sawtooth", "Pulse", "Sidechain", "FM Synth"}, 0));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 0.5f, 1.0f));
        addParam(FX_PARAM_FLOAT("envelopeAttack", "Env Attack (ms)", 0.1f, 100.0f, 5.0f, 0.3f));
        addParam(FX_PARAM_FLOAT("envelopeRelease", "Env Release (ms)", 1.0f, 2000.0f, 100.0f, 0.3f));
        addParam(FX_PARAM_FLOAT("bandwidth", "Bandwidth", 0.1f, 2.0f, 1.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("carrierPitch", "Carrier Pitch", -24.0f, 24.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("unvoicedMix", "Unvoiced Mix", 0.0f, 1.0f, 0.1f, 1.0f));
        addParam(FX_PARAM_BOOL("highFreqBoost", "HF Boost", true));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setBands(int bands) { setParam("bands", (float)bands); }
    void setCarrierType(int type) { setParam("carrier", (float)type); }
    void setMix(float mix) { setParam("mix", mix); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        numChannels = (int)spec.numChannels;
        maxBlockSize = (int)spec.maximumBlockSize;
        
        // Initialize filter banks for analysis and synthesis
        initializeFilterBanks();
        
        // Carrier generators
        noiseGen.reset();
        sawGen.reset();
        pulseGen.reset();
        fmSynth.reset();
        
        // Envelope followers
        envelopes.clear();
        for (int i = 0; i < maxBands; ++i)
        {
            envelopes.emplace_back(std::make_unique<EnvelopeFollower>(spec.sampleRate));
        }
        
        // Sidechain input buffer
        sidechainBuffer.setSize(numChannels, maxBlockSize);
        sidechainBuffer.clear();
        
        // Temp buffers
        analysisBuffer.setSize(maxBands, maxBlockSize);
        synthesisBuffer.setSize(maxBands, maxBlockSize);
        carrierBuffer.setSize(numChannels, maxBlockSize);
    }

    void resetInternal() override
    {
        for (auto& env : envelopes) env->reset();
        for (auto& f : analysisFilters) f.reset();
        for (auto& f : synthesisFilters) f.reset();
        noiseGen.reset();
        sawGen.reset();
        pulseGen.reset();
        fmSynth.reset();
        analysisBuffer.clear();
        synthesisBuffer.clear();
        carrierBuffer.clear();
        sidechainBuffer.clear();
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int bands = (int)getParam("bands");
        float mix = getParam("mix");
        int carrierType = (int)getParam("carrier");
        float envAttack = getParam("envelopeAttack");
        float envRelease = getParam("envelopeRelease");
        float bandwidth = getParam("bandwidth");
        float carrierPitch = getParam("carrierPitch");
        float unvoicedMix = getParam("unvoicedMix");
        bool hfBoost = getParam("highFreqBoost") > 0.5f;
        
        if (bands != currentBands)
        {
            currentBands = bands;
            initializeFilterBanks();
        }
        
        // Update envelope parameters
        for (auto& env : envelopes)
        {
            env->setAttack(envAttack);
            env->setRelease(envRelease);
        }
        
        // Generate carrier signal
        generateCarrier(carrierType, carrierPitch, numSamples);
        
        // Process each channel
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            float* out = buffer.getWritePointer(ch);
            
            // Analysis: filter input into bands
            for (int b = 0; b < bands; ++b)
            {
                analysisFilters[b].process(in, analysisBuffer.getWritePointer(b), numSamples);
            }
            
            // Extract envelopes
            for (int b = 0; b < bands; ++b)
            {
                const float* bandSignal = analysisBuffer.getReadPointer(b);
                float* envSignal = synthesisBuffer.getWritePointer(b);
                
                for (int i = 0; i < numSamples; ++i)
                {
                    envSignal[i] = envelopes[b]->process(std::abs(bandSignal[i]));
                }
            }
            
            // Synthesis: modulate carrier with envelopes
            float* carrier = carrierBuffer.getWritePointer(ch);
            for (int b = 0; b < bands; ++b)
            {
                const float* env = synthesisBuffer.getReadPointer(b);
                float* synthOut = tempSynthBuffer.getWritePointer(b);
                
                // Apply envelope to carrier
                for (int i = 0; i < numSamples; ++i)
                {
                    synthOut[i] = carrier[i] * env[i];
                }
                
                // Filter through synthesis filter bank
                synthesisFilters[b].process(synthOut, synthOut, numSamples);
            }
            
            // Sum all bands
            std::fill(out, out + numSamples, 0.0f);
            for (int b = 0; b < bands; ++b)
            {
                const float* band = tempSynthBuffer.getReadPointer(b);
                for (int i = 0; i < numSamples; ++i)
                {
                    out[i] += band[i];
                }
            }
            
            // Add unvoiced component (high-pass filtered original)
            if (unvoicedMix > 0.0f)
            {
                unvoicedFilter.process(in, tempBuffer.getWritePointer(ch), numSamples);
                for (int i = 0; i < numSamples; ++i)
                {
                    out[i] += tempBuffer.getSample(ch, i) * unvoicedMix;
                }
            }
            
            // High frequency boost
            if (hfBoost)
            {
                hfBoostFilter.process(out, out, numSamples);
            }
            
            // Mix with dry
            if (mix < 1.0f)
            {
                for (int i = 0; i < numSamples; ++i)
                {
                    out[i] = in[i] * (1.0f - mix) + out[i] * mix;
                }
            }
        }
    }

private:
    void initializeFilterBanks()
    {
        int bands = currentBands;
        
        // Clear existing
        analysisFilters.clear();
        synthesisFilters.clear();
        
        // Create bandpass filters for each band
        // Use mel-scale or bark-scale spacing for perceptual uniformity
        for (int b = 0; b < bands; ++b)
        {
            // Calculate center frequency (mel scale)
            float melMin = 1127.0f * std::log(1.0f + 80.0f / 700.0f);
            float melMax = 1127.0f * std::log(1.0f + 8000.0f / 700.0f);
            float melCenter = melMin + (melMax - melMin) * (b + 0.5f) / bands;
            float centerFreq = 700.0f * (std::exp(melCenter / 1127.0f) - 1.0f);
            
            // Bandwidth
            float bw = centerFreq / (1.5f * getParam("bandwidth"));
            
            analysisFilters.emplace_back(centerFreq, bw, sampleRate);
            synthesisFilters.emplace_back(centerFreq, bw, sampleRate);
        }
        
        // Resize buffers
        analysisBuffer.setSize(bands, maxBlockSize);
        synthesisBuffer.setSize(bands, maxBlockSize);
        tempSynthBuffer.setSize(bands, maxBlockSize);
        
        // Resize envelopes
        while ((int)envelopes.size() < bands)
        {
            envelopes.emplace_back(std::make_unique<EnvelopeFollower>(sampleRate));
        }
        
        // Unvoiced filter (highpass above 4kHz)
        unvoicedFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeHighPass(sampleRate, 4000.0f, 0.707f));
        
        // HF boost filter
        hfBoostFilter = juce::dsp::IIR::Filter<float>(
            juce::dsp::IIR::Coefficients<float>::makeHighShelf(sampleRate, 3000.0f, 0.707f, juce::Decibels::decibelsToGain(6.0f)));
    }
    
    void generateCarrier(int type, float pitchOffset, int numSamples)
    {
        float pitchRatio = std::pow(2.0f, pitchOffset / 12.0f);
        float baseFreq = 110.0f * pitchRatio; // A2 base
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* carrier = carrierBuffer.getWritePointer(ch);
            
            switch (type)
            {
                case 0: // White Noise
                    for (int i = 0; i < numSamples; ++i)
                    {
                        carrier[i] = noiseGen.nextFloat() * 2.0f - 1.0f;
                    }
                    break;
                    
                case 1: // Sawtooth
                    for (int i = 0; i < numSamples; ++i)
                    {
                        carrier[i] = sawGen.nextSample();
                    }
                    break;
                    
                case 2: // Pulse
                    for (int i = 0; i < numSamples; ++i)
                    {
                        carrier[i] = pulseGen.nextSample();
                    }
                    break;
                    
                case 3: // Sidechain
                    // Use sidechain input (copy from buffer)
                    if (sidechainBuffer.getNumSamples() >= numSamples)
                    {
                        for (int i = 0; i < numSamples; ++i)
                        {
                            carrier[i] = sidechainBuffer.getSample(ch % sidechainBuffer.getNumChannels(), i);
                        }
                    }
                    else
                    {
                        // Fallback to noise
                        for (int i = 0; i < numSamples; ++i)
                        {
                            carrier[i] = noiseGen.nextFloat() * 2.0f - 1.0f;
                        }
                    }
                    break;
                    
                case 4: // FM Synth
                    for (int i = 0; i < numSamples; ++i)
                    {
                        carrier[i] = fmSynth.nextSample(baseFreq);
                    }
                    break;
            }
        }
    }

    // ========================================================================
    // Helper Classes
    // ========================================================================
    
    // Bandpass filter with configurable Q
    class BandpassFilter
    {
    public:
        BandpassFilter() = default;
        BandpassFilter(float freq, float bw, double sr) { set(freq, bw, sr); }
        
        void set(float freq, float bw, double sr)
        {
            sampleRate = sr;
            float Q = freq / bw;
            filter = juce::dsp::IIR::Filter<float>(
                juce::dsp::IIR::Coefficients<float>::makeBandPass(sr, freq, Q));
        }
        
        void reset() { filter.reset(); }
        
        void process(const float* in, float* out, int n)
        {
            juce::dsp::AudioBlock<float> block(const_cast<float*>(in), 1, n);
            juce::dsp::AudioBlock<float> outBlock(out, 1, n);
            juce::dsp::ProcessContextReplacing<float> context(block);
            filter.process(context);
            std::copy(block.getChannelPointer(0), block.getChannelPointer(0) + n, out);
        }
        
    private:
        double sampleRate = 44100.0;
        juce::dsp::IIR::Filter<float> filter;
    };
    
    // Envelope follower
    class EnvelopeFollower
    {
    public:
        EnvelopeFollower(double sr) : sampleRate(sr) { updateCoeffs(); }
        
        void setAttack(float ms) { attackMs = ms; updateCoeffs(); }
        void setRelease(float ms) { releaseMs = ms; updateCoeffs(); }
        void reset() { envelope = 0.0f; }
        
        float process(float input)
        {
            float target = input;
            if (target > envelope)
                envelope += attackCoeff * (target - envelope);
            else
                envelope += releaseCoeff * (target - envelope);
            return envelope;
        }
        
    private:
        void updateCoeffs()
        {
            attackCoeff = 1.0f - std::exp(-1.0f / (attackMs * 0.001f * sampleRate));
            releaseCoeff = 1.0f - std::exp(-1.0f / (releaseMs * 0.001f * sampleRate));
        }
        
        double sampleRate;
        float attackMs = 5.0f;
        float releaseMs = 100.0f;
        float attackCoeff = 0.01f;
        float releaseCoeff = 0.001f;
        float envelope = 0.0f;
    };
    
    // Noise generator
    class NoiseGenerator
    {
    public:
        float nextFloat() { return (float)random.nextFloat(); }
        void reset() { random.setSeedRandomly(); }
    private:
        juce::Random random;
    };
    
    // Sawtooth oscillator
    class SawOscillator
    {
    public:
        SawOscillator() : phase(0.0f) {}
        float nextSample() 
        { 
            float out = phase * 2.0f - 1.0f;
            phase += phaseInc;
            if (phase >= 1.0f) phase -= 1.0f;
            return out;
        }
        void setFrequency(float freq, double sr) { phaseInc = freq / sr; }
        void reset() { phase = 0.0f; }
    private:
        float phase, phaseInc = 0.0f;
    };
    
    // Pulse oscillator
    class PulseOscillator
    {
    public:
        PulseOscillator() : phase(0.0f), pulseWidth(0.5f) {}
        float nextSample() 
        { 
            float out = (phase < pulseWidth) ? 1.0f : -1.0f;
            phase += phaseInc;
            if (phase >= 1.0f) phase -= 1.0f;
            return out;
        }
        void setFrequency(float freq, double sr) { phaseInc = freq / sr; }
        void setPulseWidth(float pw) { pulseWidth = juce::jlimit(0.01f, 0.99f, pw); }
        void reset() { phase = 0.0f; }
    private:
        float phase, phaseInc = 0.0f, pulseWidth;
    };
    
    // Simple FM Synth
    class FMSynth
    {
    public:
        FMSynth() : carrierPhase(0.0f), modPhase(0.0f) {}
        float nextSample(float baseFreq)
        {
            float modFreq = baseFreq * 2.0f; // 2:1 ratio
            float modIndex = 3.0f;
            
            float mod = std::sin(modPhase) * modIndex;
            float carrier = std::sin(carrierPhase + mod);
            
            carrierPhase += baseFreq * 2.0f * juce::MathConstants<float>::pi / sampleRate;
            modPhase += modFreq * 2.0f * juce::MathConstants<float>::pi / sampleRate;
            
            if (carrierPhase > 2.0f * juce::MathConstants<float>::pi) carrierPhase -= 2.0f * juce::MathConstants<float>::pi;
            if (modPhase > 2.0f * juce::MathConstants<float>::pi) modPhase -= 2.0f * juce::MathConstants<float>::pi;
            
            return carrier;
        }
        void setSampleRate(double sr) { sampleRate = sr; }
        void reset() { carrierPhase = 0.0f; modPhase = 0.0f; }
    private:
        double sampleRate = 44100.0;
        float carrierPhase, modPhase;
    };

    // Member variables
    int currentBands = 16;
    int maxBands = 32;
    int numChannels = 2;
    int maxBlockSize = 512;
    double sampleRate = 44100.0;
    
    std::vector<BandpassFilter> analysisFilters;
    std::vector<BandpassFilter> synthesisFilters;
    std::vector<std::unique_ptr<EnvelopeFollower>> envelopes;
    
    juce::AudioBuffer<float> analysisBuffer;
    juce::AudioBuffer<float> synthesisBuffer;
    juce::AudioBuffer<float> tempSynthBuffer;
    juce::AudioBuffer<float> carrierBuffer;
    juce::AudioBuffer<float> sidechainBuffer;
    juce::AudioBuffer<float> tempBuffer;
    
    NoiseGenerator noiseGen;
    SawOscillator sawGen;
    PulseOscillator pulseGen;
    FMSynth fmSynth;
    
    juce::dsp::IIR::Filter<float> unvoicedFilter;
    juce::dsp::IIR::Filter<float> hfBoostFilter;
};
