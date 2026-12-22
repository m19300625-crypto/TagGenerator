#pragma once

#include "FXModule.h"
#include <JuceHeader.h>

// ============================================================================
// Compressor Module (Multi-band, sidechain, saturation, auto-gain)
// ============================================================================
class CompressorModule : public FXModuleBase
{
public:
    CompressorModule()
        : FXModuleBase(FXModuleID::compressor, "Compressor")
    {
        addParam(FX_PARAM_BOOL("enabled", "Enable", true));
        addParam(FX_PARAM_CHOICE("mode", "Mode",
            juce::StringArray{"Single Band", "Multi-Band (3)", "Multi-Band (4)", "Upward", "Parallel"}, 0));
        addParam(FX_PARAM_FLOAT("threshold", "Threshold (dB)", -60.0f, 0.0f, -12.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("ratio", "Ratio", 1.0f, 30.0f, 4.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("knee", "Knee (dB)", 0.0f, 24.0f, 6.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("attack", "Attack (ms)", 0.01f, 200.0f, 3.0f, 0.3f));
        addParam(FX_PARAM_FLOAT("release", "Release (ms)", 5.0f, 5000.0f, 100.0f, 0.3f));
        addParam(FX_PARAM_FLOAT("makeup", "Makeup Gain (dB)", -24.0f, 24.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_BOOL("autoGain", "Auto Gain", true));
        addParam(FX_PARAM_FLOAT("mix", "Mix", 0.0f, 1.0f, 1.0f, 1.0f));
        
        // Sidechain
        addParam(FX_PARAM_BOOL("sidechainEnable", "Sidechain Enable", false));
        addParam(FX_PARAM_FLOAT("sidechainHP", "SC Highpass (Hz)", 20.0f, 1000.0f, 100.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("sidechainLP", "SC Lowpass (Hz)", 1000.0f, 20000.0f, 10000.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("sidechainGain", "SC Gain (dB)", -24.0f, 24.0f, 0.0f, 1.0f));
        
        // Saturation/Color
        addParam(FX_PARAM_BOOL("satEnable", "Saturation Enable", false));
        addParam(FX_PARAM_CHOICE("satType", "Sat Type",
            juce::StringArray{"Tube", "Tape", "Transformer", "Soft Clip"}, 0));
        addParam(FX_PARAM_FLOAT("satAmount", "Sat Amount", 0.0f, 1.0f, 0.3f, 1.0f));
        
        // Lookahead
        addParam(FX_PARAM_FLOAT("lookahead", "Lookahead (ms)", 0.0f, 10.0f, 0.0f, 1.0f));
        
        // Stereo linking
        addParam(FX_PARAM_FLOAT("stereoLink", "Stereo Link", 0.0f, 1.0f, 1.0f, 1.0f));
        
        // Output
        addParam(FX_PARAM_FLOAT("outputGain", "Output Gain (dB)", -24.0f, 24.0f, 0.0f, 1.0f));
        addParam(FX_PARAM_FLOAT("outputPan", "Output Pan", -1.0f, 1.0f, 0.0f, 1.0f));
    }

    void setEnabled(bool enabled) { setParam("enabled", enabled ? 1.0f : 0.0f); }
    void setThreshold(float db) { setParam("threshold", db); }
    void setRatio(float ratio) { setParam("ratio", ratio); }
    void setAttack(float ms) { setParam("attack", ms); }
    void setRelease(float ms) { setParam("release", ms); }
    void setMakeupGain(float db) { setParam("makeup", db); }

protected:
    void prepareInternal(const juce::dsp::ProcessSpec& spec) override
    {
        sampleRate = spec.sampleRate;
        numChannels = (int)spec.numChannels;
        maxBlockSize = (int)spec.maximumBlockSize;
        
        // Initialize compressors
        compressors.clear();
        scFilters.clear();
        
        int bands = getNumBands();
        for (int b = 0; b < bands; ++b)
        {
            for (int ch = 0; ch < numChannels; ++ch)
            {
                compressors.emplace_back(std::make_unique<CompressorChannel>(sampleRate));
            }
        }
        
        // Sidechain filters
        for (int ch = 0; ch < numChannels; ++ch)
        {
            scFilters.emplace_back(std::make_unique<SidechainFilter>(sampleRate));
        }
        
        // Lookahead delay
        lookaheadBuffer.setSize(numChannels, (int)(sampleRate * 0.01f) + 1);
        lookaheadBuffer.clear();
        lookaheadPos = 0;
        
        // Crossover filters for multi-band
        updateCrossovers();
        
        // Saturation
        saturator.reset();
        
        // Metering
        grMeters.assign(numChannels, 0.0f);
    }

    void resetInternal() override
    {
        for (auto& c : compressors) c->reset();
        for (auto& f : scFilters) f->reset();
        lookaheadBuffer.clear();
        lookaheadPos = 0;
        saturator.reset();
        std::fill(grMeters.begin(), grMeters.end(), 0.0f);
    }

    void processInternal(juce::AudioBuffer<float>& buffer) override
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        bool enabled = getParam("enabled") > 0.5f;
        if (!enabled) return;
        
        int mode = (int)getParam("mode");
        float threshold = getParam("threshold");
        float ratio = getParam("ratio");
        float knee = getParam("knee");
        float attackMs = getParam("attack");
        float releaseMs = getParam("release");
        float makeupDb = getParam("makeup");
        bool autoGain = getParam("autoGain") > 0.5f;
        float mix = getParam("mix");
        bool scEnable = getParam("sidechainEnable") > 0.5f;
        float scHP = getParam("sidechainHP");
        float scLP = getParam("sidechainLP");
        float scGainDb = getParam("sidechainGain");
        bool satEnable = getParam("satEnable") > 0.5f;
        int satType = (int)getParam("satType");
        float satAmount = getParam("satAmount");
        float lookaheadMs = getParam("lookahead");
        float stereoLink = getParam("stereoLink");
        float outputGainDb = getParam("outputGain");
        float outputPan = getParam("outputPan");
        
        float makeupGain = juce::Decibels::decibelsToGain(makeupDb);
        float scGain = juce::Decibels::decibelsToGain(scGainDb);
        float outputGain = juce::Decibels::decibelsToGain(outputGainDb);
        
        // Update compressor parameters
        for (auto& c : compressors)
        {
            c->setParams(threshold, ratio, knee, attackMs, releaseMs, autoGain);
        }
        
        // Update sidechain filters
        for (auto& f : scFilters)
        {
            f->update(scHP, scLP, sampleRate);
        }
        
        // Update crossovers if multi-band
        if (mode >= 1 && mode <= 2)
        {
            updateCrossovers();
        }
        
        // Update lookahead buffer size
        int lookaheadSamples = (int)(lookaheadMs * 0.001f * sampleRate);
        if (lookaheadBuffer.getNumSamples() != lookaheadSamples + 1)
        {
            lookaheadBuffer.setSize(numChannels, lookaheadSamples + 1);
            lookaheadBuffer.clear();
            lookaheadPos = 0;
        }
        
        // Process based on mode
        switch (mode)
        {
            case 0: // Single Band
                processSingleBand(buffer, scEnable, scGain, stereoLink, lookaheadSamples, 
                                satEnable, satType, satAmount, makeupGain, mix, outputGain, outputPan);
                break;
            case 1: // Multi-Band 3
            case 2: // Multi-Band 4
                processMultiBand(buffer, mode == 1 ? 3 : 4, scEnable, scGain, stereoLink, lookaheadSamples,
                               satEnable, satType, satAmount, makeupGain, mix, outputGain, outputPan);
                break;
            case 3: // Upward Compression
                processUpward(buffer, scEnable, scGain, stereoLink, lookaheadSamples,
                            satEnable, satType, satAmount, makeupGain, mix, outputGain, outputPan);
                break;
            case 4: // Parallel (NY Style)
                processParallel(buffer, scEnable, scGain, stereoLink, lookaheadSamples,
                              satEnable, satType, satAmount, makeupGain, mix, outputGain, outputPan);
                break;
        }
    }

private:
    int getNumBands() const
    {
        int mode = (int)getParam("mode");
        if (mode == 1) return 3;
        if (mode == 2) return 4;
        return 1;
    }
    
    void updateCrossovers()
    {
        // 3-band: 200Hz, 2kHz | 4-band: 150Hz, 1kHz, 5kHz
        int bands = getNumBands();
        crossoverFreqs.clear();
        
        if (bands == 3)
        {
            crossoverFreqs = { 200.0f, 2000.0f };
        }
        else if (bands == 4)
        {
            crossoverFreqs = { 150.0f, 1000.0f, 5000.0f };
        }
        
        // Rebuild crossover filters
        crossoverFilters.clear();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            for (size_t i = 0; i < crossoverFreqs.size(); ++i)
            {
                crossoverFilters.emplace_back(std::make_unique<LinkwitzRiley4>(sampleRate));
                crossoverFilters.back()->setCrossover(crossoverFreqs[i]);
            }
        }
    }
    
    // Linkwitz-Riley 4th order crossover
    class LinkwitzRiley4
    {
    public:
        LinkwitzRiley4(double sr) : sampleRate(sr) {}
        
        void setCrossover(float freq)
        {
            crossoverFreq = freq;
            float w0 = 2.0f * juce::MathConstants<float>::pi * freq / sampleRate;
            float cos_w0 = std::cos(w0);
            float sin_w0 = std::sin(w0);
            float alpha = sin_w0 / (2.0f * 0.7071f); // Q = 0.7071 for LR4
            
            // Lowpass coefficients (biquad)
            float b0 = (1.0f - cos_w0) * 0.5f;
            float b1 = 1.0f - cos_w0;
            float b2 = b0;
            float a0 = 1.0f + alpha;
            float a1 = -2.0f * cos_w0;
            float a2 = 1.0f - alpha;
            
            lpCoeffs = { b0/a0, b1/a0, b2/a0, 1.0f, a1/a0, a2/a0 };
            
            // Highpass coefficients
            float hp_b0 = (1.0f + cos_w0) * 0.5f;
            float hp_b1 = -(1.0f + cos_w0);
            float hp_b2 = hp_b0;
            float hp_a0 = 1.0f + alpha;
            float hp_a1 = -2.0f * cos_w0;
            float hp_a2 = 1.0f - alpha;
            
            hpCoeffs = { hp_b0/hp_a0, hp_b1/hp_a0, hp_b2/hp_a0, 1.0f, hp_a1/hp_a0, hp_a2/hp_a0 };
            
            reset();
        }
        
        void reset()
        {
            lpState = {0,0,0,0};
            hpState = {0,0,0,0};
        }
        
        void process(float input, float& lowOut, float& highOut)
        {
            // Lowpass
            float lpIn = input;
            float lpOutVal = lpCoeffs[0]*lpIn + lpCoeffs[1]*lpState[0] + lpCoeffs[2]*lpState[1]
                           - lpCoeffs[4]*lpState[2] - lpCoeffs[5]*lpState[3];
            lpState[3] = lpState[2];
            lpState[2] = lpState[1];
            lpState[1] = lpState[0];
            lpState[0] = lpIn;
            lowOut = lpOutVal;
            
            // Highpass
            float hpIn = input;
            float hpOutVal = hpCoeffs[0]*hpIn + hpCoeffs[1]*hpState[0] + hpCoeffs[2]*hpState[1]
                           - hpCoeffs[4]*hpState[2] - hpCoeffs[5]*hpState[3];
            hpState[3] = hpState[2];
            hpState[2] = hpState[1];
            hpState[1] = hpState[0];
            hpState[0] = hpIn;
            highOut = hpOutVal;
        }
        
    private:
        double sampleRate;
        float crossoverFreq;
        float lpCoeffs[6], hpCoeffs[6];
        float lpState[4], hpState[4];
    };
    
    // Single compressor channel
    class CompressorChannel
    {
    public:
        CompressorChannel(double sr) : sampleRate(sr) { reset(); }
        
        void reset()
        {
            envelope = 0.0f;
            gain = 1.0f;
        }
        
        void setParams(float thresh, float rat, float kn, float atk, float rel, bool autoG)
        {
            threshold = thresh;
            ratio = rat;
            knee = kn;
            attackCoeff = std::exp(-1.0f / (atk * 0.001f * sampleRate));
            releaseCoeff = std::exp(-1.0f / (rel * 0.001f * sampleRate));
            autoGain = autoG;
        }
        
        float process(float input, float sidechain = 0.0f)
        {
            // Use sidechain if provided, else input
            float detect = sidechain > 0.0f ? sidechain : std::abs(input);
            float detectDb = juce::Decibels::gainToDecibels(detect, -100.0f);
            
            // Static curve with knee
            float gainDb = 0.0f;
            if (detectDb > threshold)
            {
                float over = detectDb - threshold;
                if (knee > 0.0f && over < knee)
                {
                    // Soft knee
                    gainDb = -over * over / (2.0f * knee) * (1.0f - 1.0f/ratio);
                }
                else
                {
                    // Hard knee
                    gainDb = -over * (1.0f - 1.0f/ratio);
                }
            }
            
            // Envelope follower on gain reduction
            float targetGain = juce::Decibels::decibelsToGain(gainDb);
            if (targetGain < envelope)
                envelope = targetGain + attackCoeff * (envelope - targetGain);
            else
                envelope = targetGain + releaseCoeff * (envelope - targetGain);
            
            gain = envelope;
            
            // Auto makeup gain
            float makeup = autoGain ? (1.0f / juce::jmax(0.001f, gain)) : 1.0f;
            
            return input * gain * makeup;
        }
        
        float getGainReduction() const { return gain; }
        
    private:
        double sampleRate;
        float threshold = -12.0f;
        float ratio = 4.0f;
        float knee = 6.0f;
        float attackCoeff = 0.9f;
        float releaseCoeff = 0.99f;
        bool autoGain = true;
        float envelope = 1.0f;
        float gain = 1.0f;
    };
    
    // Sidechain filter
    class SidechainFilter
    {
    public:
        SidechainFilter(double sr) : sampleRate(sr) {}
        
        void update(float hp, float lp, double sr)
        {
            sampleRate = sr;
            hpFilter = juce::dsp::IIR::Filter<float>(
                juce::dsp::IIR::Coefficients<float>::makeHighPass(sr, hp, 0.707f));
            lpFilter = juce::dsp::IIR::Filter<float>(
                juce::dsp::IIR::Coefficients<float>::makeLowPass(sr, lp, 0.707f));
        }
        
        void reset() { hpFilter.reset(); lpFilter.reset(); }
        
        float process(float input)
        {
            return lpFilter.processSample(hpFilter.processSample(input));
        }
        
    private:
        double sampleRate;
        juce::dsp::IIR::Filter<float> hpFilter, lpFilter;
    };
    
    // Saturator
    class Saturator
    {
    public:
        void reset() {}
        
        float process(float input, int type, float amount)
        {
            if (amount <= 0.0f) return input;
            
            float x = input * (1.0f + amount * 9.0f); // 1x to 10x drive
            float y = 0.0f;
            
            switch (type)
            {
                case 0: // Tube
                    y = (1.0f - std::exp(-x)) / (1.0f + std::exp(-x));
                    break;
                case 1: // Tape
                    y = std::tanh(x * 1.2f) * (1.0f + 0.2f * std::abs(x));
                    y = juce::jlimit(-1.0f, 1.0f, y);
                    break;
                case 2: // Transformer
                    y = x / (1.0f + std::abs(x * 0.5f));
                    break;
                case 3: // Soft Clip
                    y = std::tanh(x);
                    break;
            }
            
            // Mix with dry
            return input * (1.0f - amount) + y * amount;
        }
    };
    
    void processSingleBand(juce::AudioBuffer<float>& buffer, bool scEnable, float scGain, 
                           float stereoLink, int lookaheadSamples,
                           bool satEnable, int satType, float satAmount,
                           float makeupGain, float mix, float outputGain, float outputPan)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            auto& comp = *compressors[ch];
            auto& scFilter = *scFilters[ch];
            
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];
                
                // Lookahead: read delayed input, write current to buffer
                float delayedX = x;
                if (lookaheadSamples > 0)
                {
                    delayedX = lookaheadBuffer.getSample(ch, lookaheadPos);
                    lookaheadBuffer.setSample(ch, lookaheadPos, x);
                    lookaheadPos = (lookaheadPos + 1) % lookaheadBuffer.getNumSamples();
                }
                
                // Sidechain
                float scSignal = 0.0f;
                if (scEnable)
                {
                    // In real implementation, this would come from sidechain input
                    // For now, use filtered version of input
                    scSignal = scFilter.process(std::abs(x)) * scGain;
                }
                
                // Stereo linking: average gain reduction
                float linkedGain = 1.0f;
                if (stereoLink > 0.0f && numChannels == 2)
                {
                    // Simplified - would need cross-channel communication
                }
                
                // Compress
                float y = comp.process(delayedX, scSignal);
                
                // Saturation
                if (satEnable)
                {
                    y = saturator.process(y, satType, satAmount);
                }
                
                // Mix and output gain
                y = x * (1.0f - mix) + y * mix * makeupGain * outputGain;
                
                // Pan
                if (numChannels == 2 && outputPan != 0.0f)
                {
                    // Simplified pan
                }
                
                data[i] = y;
            }
        }
        
        // Update GR meters
        for (int ch = 0; ch < numChannels; ++ch)
        {
            grMeters[ch] = compressors[ch]->getGainReduction();
        }
    }
    
    void processMultiBand(juce::AudioBuffer<float>& buffer, int bands, bool scEnable, float scGain,
                          float stereoLink, int lookaheadSamples,
                          bool satEnable, int satType, float satAmount,
                          float makeupGain, float mix, float outputGain, float outputPan)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        // Split into bands
        std::vector<juce::AudioBuffer<float>> bandBuffers(bands);
        for (int b = 0; b < bands; ++b)
        {
            bandBuffers[b].setSize(numChannels, numSamples);
            bandBuffers[b].clear();
        }
        
        // Crossover splitting
        for (int ch = 0; ch < numChannels; ++ch)
        {
            const float* in = buffer.getReadPointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float sample = in[i];
                float low, high;
                
                // Process through crossover chain
                for (size_t x = 0; x < crossoverFilters.size() / numChannels; ++x)
                {
                    int filterIdx = ch * (crossoverFilters.size() / numChannels) + x;
                    float l, h;
                    crossoverFilters[filterIdx]->process(sample, l, h);
                    sample = h; // Continue with highpass for next crossover
                    bandBuffers[x].setSample(ch, i, l);
                }
                // Last band gets remaining highpass
                bandBuffers[bands - 1].setSample(ch, i, sample);
            }
        }
        
        // Compress each band
        for (int b = 0; b < bands; ++b)
        {
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = bandBuffers[b].getWritePointer(ch);
                int compIdx = b * numChannels + ch;
                auto& comp = *compressors[compIdx];
                auto& scFilter = *scFilters[ch];
                
                for (int i = 0; i < numSamples; ++i)
                {
                    float x = data[i];
                    float scSignal = scEnable ? scFilter.process(std::abs(x)) * scGain : 0.0f;
                    float y = comp.process(x, scSignal);
                    
                    if (satEnable)
                        y = saturator.process(y, satType, satAmount);
                    
                    data[i] = x * (1.0f - mix) + y * mix * makeupGain;
                }
            }
        }
        
        // Recombine bands
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* out = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float sum = 0.0f;
                for (int b = 0; b < bands; ++b)
                {
                    sum += bandBuffers[b].getSample(ch, i);
                }
                out[i] = sum * outputGain;
            }
        }
    }
    
    void processUpward(juce::AudioBuffer<float>& buffer, bool scEnable, float scGain,
                       float stereoLink, int lookaheadSamples,
                       bool satEnable, int satType, float satAmount,
                       float makeupGain, float mix, float outputGain, float outputPan)
    {
        // Upward compression: boost quiet signals
        // Invert the detection logic
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            auto& comp = *compressors[ch];
            auto& scFilter = *scFilters[ch];
            
            for (int i = 0; i < numSamples; ++i)
            {
                float x = data[i];
                float absX = std::abs(x);
                
                // Upward: boost signals below threshold
                float scSignal = scEnable ? scFilter.process(absX) * scGain : 0.0f;
                
                // Custom upward processing
                float detectDb = juce::Decibels::gainToDecibels(absX, -100.0f);
                float threshold = getParam("threshold");
                
                if (detectDb < threshold)
                {
                    float under = threshold - detectDb;
                    float boostDb = under * (getParam("ratio") - 1.0f);
                    float boostGain = juce::Decibels::decibelsToGain(boostDb);
                    x *= boostGain;
                }
                
                if (satEnable)
                    x = saturator.process(x, satType, satAmount);
                
                data[i] = x * outputGain;
            }
        }
    }
    
    void processParallel(juce::AudioBuffer<float>& buffer, bool scEnable, float scGain,
                         float stereoLink, int lookaheadSamples,
                         bool satEnable, int satType, float satAmount,
                         float makeupGain, float mix, float outputGain, float outputPan)
    {
        // Parallel compression: heavy compression blended with dry
        // This is essentially the same as single band but with extreme settings
        processSingleBand(buffer, scEnable, scGain, stereoLink, lookaheadSamples,
                         satEnable, satType, satAmount, makeupGain, mix, outputGain, outputPan);
    }

    // Member variables
    double sampleRate = 44100.0;
    int numChannels = 2;
    int maxBlockSize = 512;
    
    std::vector<std::unique_ptr<CompressorChannel>> compressors;
    std::vector<std::unique_ptr<SidechainFilter>> scFilters;
    std::vector<std::unique_ptr<LinkwitzRiley4>> crossoverFilters;
    std::vector<float> crossoverFreqs;
    
    juce::AudioBuffer<float> lookaheadBuffer;
    int lookaheadPos = 0;
    
    Saturator saturator;
    std::vector<float> grMeters;
};
