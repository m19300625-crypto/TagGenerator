#pragma once

#include <JuceHeader.h>
#include <functional>

// ============================================================================
// TTS Engine Interface
// ============================================================================
class TTSEngine
{
public:
    virtual ~TTSEngine() = default;

    // Factory method
    static std::unique_ptr<TTSEngine> create();

    // Initialization
    virtual void prepare(double sampleRate) = 0;
    virtual void release() = 0;

    // Main synthesis function
    // Returns true on success, false on failure
    // Progress callback: 0.0 to 1.0
    virtual bool speak(const juce::String& text,
                       int voiceIndex,
                       float rate,
                       float pitch,
                       float volume,
                       juce::AudioBuffer<float>& outputBuffer,
                       std::function<void(float)> progressCallback) = 0;

    // Voice enumeration
    virtual juce::StringArray getAvailableVoices() = 0;
    virtual juce::String getVoiceName(int index) = 0;

    // Check if engine is available
    virtual bool isAvailable() const = 0;
};

// ============================================================================
// Windows SAPI Implementation (forward declaration)
// ============================================================================
#ifdef JUCE_WINDOWS
class WindowsTTS : public TTSEngine
{
public:
    WindowsTTS();
    ~WindowsTTS() override;

    void prepare(double sampleRate) override;
    void release() override;
    bool speak(const juce::String& text, int voiceIndex, float rate, float pitch, float volume,
               juce::AudioBuffer<float>& outputBuffer, std::function<void(float)> progressCallback) override;
    juce::StringArray getAvailableVoices() override;
    juce::String getVoiceName(int index) override;
    bool isAvailable() const override;

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
    double sampleRate = 44100.0;
    bool initialized = false;
};
#endif

// ============================================================================
// macOS Speech Synthesis Implementation (forward declaration)
// ============================================================================
#ifdef JUCE_MAC
class MacOSTTS : public TTSEngine
{
public:
    MacOSTTS();
    ~MacOSTTS() override;

    void prepare(double sampleRate) override;
    void release() override;
    bool speak(const juce::String& text, int voiceIndex, float rate, float pitch, float volume,
               juce::AudioBuffer<float>& outputBuffer, std::function<void(float)> progressCallback) override;
    juce::StringArray getAvailableVoices() override;
    juce::String getVoiceName(int index) override;
    bool isAvailable() const override;

private:
    struct Impl;
    std::unique_ptr<Impl> pimpl;
    double sampleRate = 44100.0;
    bool initialized = false;
};
#endif

// ============================================================================
// Fallback/Dummy Implementation (for Linux or unsupported platforms)
// ============================================================================
class DummyTTS : public TTSEngine
{
public:
    void prepare(double sampleRate) override { this->sampleRate = sampleRate; }
    void release() override {}
    bool speak(const juce::String& text, int voiceIndex, float rate, float pitch, float volume,
               juce::AudioBuffer<float>& outputBuffer, std::function<void(float)> progressCallback) override
    {
        // Generate a simple test tone as placeholder
        int numSamples = (int)(sampleRate * 2.0); // 2 seconds
        outputBuffer.setSize(2, numSamples);
        outputBuffer.clear();
        
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* data = outputBuffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                float t = (float)i / sampleRate;
                data[i] = 0.3f * std::sin(2.0f * juce::MathConstants<float>::pi * 220.0f * t) * std::exp(-t * 2.0f);
            }
        }
        
        if (progressCallback) progressCallback(1.0f);
        return true;
    }
    juce::StringArray getAvailableVoices() override { return {"Dummy Voice"}; }
    juce::String getVoiceName(int index) override { return "Dummy Voice"; }
    bool isAvailable() const override { return true; }

private:
    double sampleRate = 44100.0;
};