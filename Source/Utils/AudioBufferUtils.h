#pragma once

#include <JuceHeader.h>

// ============================================================================
// Audio Buffer Utilities
// ============================================================================
namespace AudioBufferUtils
{
    // Apply gain and pan to buffer
    inline void applyGainPan(juce::AudioBuffer<float>& buffer, float gain, float pan)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();
        
        if (numChannels == 1)
        {
            buffer.applyGain(gain);
        }
        else if (numChannels == 2)
        {
            float leftGain = gain * std::cos((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            float rightGain = gain * std::sin((pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi);
            
            float* left = buffer.getWritePointer(0);
            float* right = buffer.getWritePointer(1);
            
            for (int i = 0; i < numSamples; ++i)
            {
                left[i] *= leftGain;
                right[i] *= rightGain;
            }
        }
        else
        {
            buffer.applyGain(gain);
        }
    }
    
    // Normalize buffer to peak level
    inline void normalize(juce::AudioBuffer<float>& buffer, float targetPeak = 1.0f)
    {
        float peak = 0.0f;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            peak = juce::jmax(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));
        }
        
        if (peak > 0.0f)
        {
            buffer.applyGain(targetPeak / peak);
        }
    }
    
    // Trim silence from start/end
    inline void trimSilence(juce::AudioBuffer<float>& buffer, float threshold = 0.001f)
    {
        const int numSamples = buffer.getNumSamples();
        if (numSamples == 0) return;
        
        int start = 0;
        int end = numSamples - 1;
        
        // Find start
        for (int i = 0; i < numSamples; ++i)
        {
            bool hasSignal = false;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                if (std::abs(buffer.getSample(ch, i)) > threshold)
                {
                    hasSignal = true;
                    break;
                }
            }
            if (hasSignal) { start = i; break; }
        }
        
        // Find end
        for (int i = numSamples - 1; i >= 0; --i)
        {
            bool hasSignal = false;
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            {
                if (std::abs(buffer.getSample(ch, i)) > threshold)
                {
                    hasSignal = true;
                    break;
                }
            }
            if (hasSignal) { end = i; break; }
        }
        
        if (start > 0 || end < numSamples - 1)
        {
            int newLength = end - start + 1;
            if (newLength > 0)
            {
                juce::AudioBuffer<float> trimmed(buffer.getNumChannels(), newLength);
                for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                {
                    trimmed.copyFrom(ch, 0, buffer, ch, start, newLength);
                }
                buffer = std::move(trimmed);
            }
        }
    }
    
    // Fade in/out
    inline void applyFade(juce::AudioBuffer<float>& buffer, int fadeInSamples, int fadeOutSamples)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            
            // Fade in
            for (int i = 0; i < juce::jmin(fadeInSamples, numSamples); ++i)
            {
                float t = (float)i / juce::jmax(1, fadeInSamples);
                data[i] *= t * t; // Quadratic fade
            }
            
            // Fade out
            for (int i = 0; i < juce::jmin(fadeOutSamples, numSamples); ++i)
            {
                int idx = numSamples - 1 - i;
                if (idx < fadeInSamples) break; // Don't overlap
                float t = (float)i / juce::jmax(1, fadeOutSamples);
                data[idx] *= t * t;
            }
        }
    }
    
    // Reverse buffer
    inline void reverse(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples / 2; ++i)
            {
                std::swap(data[i], data[numSamples - 1 - i]);
            }
        }
    }
    
    // Convert to mono
    inline void toMono(juce::AudioBuffer<float>& buffer)
    {
        if (buffer.getNumChannels() <= 1) return;
        
        juce::AudioBuffer<float> mono(1, buffer.getNumSamples());
        mono.clear();
        
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            mono.addFrom(0, 0, buffer, ch, 0, buffer.getNumSamples());
        }
        
        mono.applyGain(1.0f / buffer.getNumChannels());
        buffer = std::move(mono);
    }
    
    // RMS level
    inline float getRMSLevel(const juce::AudioBuffer<float>& buffer, int channel = 0)
    {
        if (channel >= buffer.getNumChannels()) return 0.0f;
        return buffer.getRMSLevel(channel, 0, buffer.getNumSamples());
    }
    
    // Peak level
    inline float getPeakLevel(const juce::AudioBuffer<float>& buffer, int channel = 0)
    {
        if (channel >= buffer.getNumChannels()) return 0.0f;
        return buffer.getMagnitude(channel, 0, buffer.getNumSamples());
    }
    
    // DC offset removal
    inline void removeDC(juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            const int n = buffer.getNumSamples();
            
            // Calculate mean
            float sum = 0.0f;
            for (int i = 0; i < n; ++i) sum += data[i];
            float mean = sum / n;
            
            // Subtract mean
            for (int i = 0; i < n; ++i) data[i] -= mean;
        }
    }
    
    // Soft clip
    inline void softClip(juce::AudioBuffer<float>& buffer, float threshold = 1.0f)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            float* data = buffer.getWritePointer(ch);
            const int n = buffer.getNumSamples();
            
            for (int i = 0; i < n; ++i)
            {
                data[i] = std::tanh(data[i] / threshold) * threshold;
            }
        }
    }
    
    // Resample (simple linear interpolation)
    inline juce::AudioBuffer<float> resample(const juce::AudioBuffer<float>& source, double srcRate, double dstRate)
    {
        if (std::abs(srcRate - dstRate) < 0.01) return source;
        
        float ratio = (float)(srcRate / dstRate);
        int newLength = (int)(source.getNumSamples() * ratio);
        
        juce::AudioBuffer<float> result(source.getNumChannels(), newLength);
        
        for (int ch = 0; ch < source.getNumChannels(); ++ch)
        {
            const float* src = source.getReadPointer(ch);
            float* dst = result.getWritePointer(ch);
            
            for (int i = 0; i < newLength; ++i)
            {
                float srcPos = i / ratio;
                int idx0 = (int)srcPos;
                int idx1 = juce::jmin(idx0 + 1, source.getNumSamples() - 1);
                float frac = srcPos - idx0;
                
                dst[i] = src[idx0] + frac * (src[idx1] - src[idx0]);
            }
        }
        
        return result;
    }
}

// ============================================================================
// Drag and Drop Support
// ============================================================================
class AudioDragAndDrop : public juce::DragAndDropContainer
{
public:
    static bool isAudioFile(const juce::String& filename)
    {
        static const juce::StringArray extensions = { ".wav", ".aiff", ".aif", ".flac", ".ogg", ".mp3" };
        for (auto& ext : extensions)
        {
            if (filename.endsWithIgnoreCase(ext)) return true;
        }
        return false;
    }
    
    static juce::StringArray getDroppedFiles(const juce::DragAndDropTarget::SourceDetails& sourceDetails)
    {
        juce::StringArray files;
        if (sourceDetails.description.isNotEmpty())
        {
            files.addTokens(sourceDetails.description.toString(), "\n", "");
        }
        return files;
    }
};