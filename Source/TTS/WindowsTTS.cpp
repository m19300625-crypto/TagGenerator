#ifdef JUCE_WINDOWS

#include "TTSEngine.h"
#include <sapi.h>
#include <sphelper.h>
#include <comdef.h>
#include <atlbase.h>

#pragma comment(lib, "sapi.lib")
#pragma comment(lib, "oleaut32.lib")

// ============================================================================
// Windows SAPI Implementation
// ============================================================================
struct WindowsTTS::Impl
{
    CComPtr<ISpVoice> voice;
    CComPtr<ISpObjectToken> currentToken;
    CComPtr<ISpAudio> audioOutput;
    CComPtr<ISpStream> memoryStream;
    CComPtr<IStream> comStream;
    
    std::vector<CComPtr<ISpObjectToken>> voices;
    double sampleRate = 44100.0;
    juce::AudioBuffer<float>* outputBuffer = nullptr;
    std::function<void(float)> progressCallback;
    juce::String currentText;
    bool isSpeaking = false;
    HRESULT lastResult = S_OK;

    // Audio format for SAPI
    WAVEFORMATEX waveFormat = {};
    
    Impl()
    {
        waveFormat.wFormatTag = WAVE_FORMAT_PCM;
        waveFormat.nChannels = 2;
        waveFormat.nSamplesPerSec = 44100;
        waveFormat.wBitsPerSample = 16;
        waveFormat.nBlockAlign = (waveFormat.nChannels * waveFormat.wBitsPerSample) / 8;
        waveFormat.nAvgBytesPerSec = waveFormat.nSamplesPerSec * waveFormat.nBlockAlign;
        waveFormat.cbSize = 0;
    }

    HRESULT initialize()
    {
        HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
        if (FAILED(hr) && hr != RPC_E_CHANGED_MODE)
            return hr;

        hr = voice.CoCreateInstance(CLSID_SpVoice);
        if (FAILED(hr)) return hr;

        // Enumerate voices
        CComPtr<ISpObjectTokenCategory> category;
        hr = SpGetCategoryFromId(SPCAT_VOICES, &category);
        if (SUCCEEDED(hr))
        {
            ULONG count = 0;
            hr = category->GetCount(&count);
            if (SUCCEEDED(hr))
            {
                voices.clear();
                for (ULONG i = 0; i < count; ++i)
                {
                    CComPtr<ISpObjectToken> token;
                    if (SUCCEEDED(category->GetTokenAt(i, &token)))
                        voices.push_back(token);
                }
            }
        }

        // Set default voice
        if (!voices.empty())
        {
            voice->SetVoice(voices[0]);
            currentToken = voices[0];
        }

        return S_OK;
    }

    void cleanup()
    {
        if (voice)
        {
            voice->Speak(nullptr, SPF_PURGEBEFORESPEAK, nullptr);
            voice.Release();
        }
        audioOutput.Release();
        memoryStream.Release();
        comStream.Release();
        CoUninitialize();
    }

    juce::StringArray getVoiceNames()
    {
        juce::StringArray names;
        for (auto& token : voices)
        {
            CComPtr<ISpDataKey> attribs;
            if (SUCCEEDED(token->OpenKey(L"Attributes", &attribs)))
            {
                WCHAR* name = nullptr;
                if (SUCCEEDED(attribs->GetStringValue(L"Name", &name)))
                {
                    names.add(juce::String(name));
                    CoTaskMemFree(name);
                }
            }
        }
        if (names.isEmpty()) names.add("Default Voice");
        return names;
    }

    bool setVoice(int index)
    {
        if (index >= 0 && index < (int)voices.size())
        {
            HRESULT hr = voice->SetVoice(voices[index]);
            if (SUCCEEDED(hr))
            {
                currentToken = voices[index];
                return true;
            }
        }
        return false;
    }

    bool setRate(float rate)
    {
        // SAPI rate: -10 to 10, we map 0.5-2.0 to -5 to 5
        int sapiRate = juce::roundToInt(juce::jmap(rate, 0.5f, 2.0f, -5, 5));
        return SUCCEEDED(voice->SetRate(sapiRate));
    }

    bool setVolume(float volume)
    {
        // SAPI volume: 0-100
        USHORT sapiVolume = (USHORT)juce::roundToInt(volume * 100.0f);
        return SUCCEEDED(voice->SetVolume(sapiVolume));
    }

    // Custom audio output to capture to memory
    class MemoryAudioOutput : public ISpAudio
    {
    public:
        MemoryAudioOutput(Impl* owner) : owner(owner), refCount(1) {}
        
        // IUnknown
        STDMETHOD(QueryInterface)(REFIID riid, void** ppv) override
        {
            if (riid == IID_IUnknown || riid == IID_ISpAudio || riid == IID_ISpEventSource || riid == IID_ISpObjectWithToken)
            {
                *ppv = static_cast<ISpAudio*>(this);
                AddRef();
                return S_OK;
            }
            *ppv = nullptr;
            return E_NOINTERFACE;
        }
        STDMETHOD_(ULONG, AddRef)() override { return ++refCount; }
        STDMETHOD_(ULONG, Release)() override { auto c = --refCount; if (c == 0) delete this; return c; }

        // ISpEventSource
        STDMETHOD(SetInterest)(ULONGLONG, ULONGLONG) override { return S_OK; }
        STDMETHOD(GetEvents)(ULONG, SPEVENT*, ULONG*) override { return S_OK; }
        STDMETHOD(GetInfo)(SPEVENTSOURCEINFO*) override { return S_OK; }

        // ISpObjectWithToken
        STDMETHOD(SetObjectToken)(ISpObjectToken*) override { return S_OK; }
        STDMETHOD(GetObjectToken)(ISpObjectToken**) override { return E_NOTIMPL; }

        // ISpAudio
        STDMETHOD(SetState)(SPAUDIOSTATE, ULONGLONG) override { return S_OK; }
        STDMETHOD(GetState)(SPAUDIOSTATE*, ULONGLONG*) override { return S_OK; }
        STDMETHOD(SetFormat)(REFGUID, const WAVEFORMATEX*) override { return S_OK; }
        STDMETHOD(GetFormat)(GUID*, WAVEFORMATEX**) override { return E_NOTIMPL; }
        STDMETHOD(GetStatus)(SPAUDIOSTATUS*) override { return S_OK; }
        STDMETHOD(SetBufferInfo)(const SPAUDIOBUFFERINFO*) override { return S_OK; }
        STDMETHOD(GetBufferInfo)(SPAUDIOBUFFERINFO*) override { return S_OK; }
        STDMETHOD(GetDefaultFormat)(GUID*, WAVEFORMATEX**) override { return E_NOTIMPL; }
        STDMETHOD(GetVolumeLevel)(ULONG*) override { return S_OK; }
        STDMETHOD(SetVolumeLevel)(ULONG) override { return S_OK; }
        STDMETHOD(GetBufferNotifySize)(ULONG*) override { return S_OK; }
        STDMETHOD(SetBufferNotifySize)(ULONG) override { return S_OK; }

    private:
        Impl* owner;
        LONG refCount;
    };

    // Simpler approach: use ISpStream with IStream on global memory
    HRESULT setupMemoryStream()
    {
        // Create a memory stream
        HRESULT hr = CreateStreamOnHGlobal(nullptr, TRUE, &comStream);
        if (FAILED(hr)) return hr;

        hr = memoryStream.CoCreateInstance(CLSID_SpMemoryStream);
        if (FAILED(hr)) return hr;

        hr = memoryStream->SetBaseStream(comStream, SPDFID_WaveFormatEx, &waveFormat);
        if (FAILED(hr)) return hr;

        hr = voice->SetOutput(memoryStream, TRUE);
        return hr;
    }

    HRESULT speakToMemory(const juce::String& text, int voiceIdx, float rate, float pitch, float volume)
    {
        if (isSpeaking) return E_FAIL;
        
        isSpeaking = true;
        lastResult = S_OK;

        // Setup
        HRESULT hr = setupMemoryStream();
        if (FAILED(hr)) { isSpeaking = false; return hr; }

        if (voiceIdx >= 0) setVoice(voiceIdx);
        setRate(rate);
        setVolume(volume);

        // Pitch is not directly supported in SAPI, would need custom DSP
        // For now, we'll handle pitch post-generation

        // Speak asynchronously
        hr = voice->Speak(text.toWideCharPointer(), SPF_ASYNC | SPF_IS_XML, nullptr);
        if (FAILED(hr)) { isSpeaking = false; return hr; }

        // Wait for completion with progress updates
        SPVOICESTATUS status = {};
        while (isSpeaking)
        {
            hr = voice->GetStatus(&status, nullptr);
            if (FAILED(hr)) break;

            if (status.dwRunningState == SPRS_DONE)
            {
                isSpeaking = false;
                break;
            }

            // Update progress based on phoneme position
            if (progressCallback && status.ulInputWordPos > 0)
            {
                // Rough progress estimation
                float prog = juce::jmin(1.0f, (float)status.ulInputWordPos / 100.0f);
                progressCallback(prog);
            }

            Sleep(50); // Poll every 50ms
        }

        // Read audio data from stream
        if (outputBuffer && SUCCEEDED(hr))
        {
            hr = readMemoryStreamToBuffer();
        }

        // Cleanup
        voice->SetOutput(nullptr, TRUE);
        memoryStream.Release();
        comStream.Release();

        return hr;
    }

    HRESULT readMemoryStreamToBuffer()
    {
        if (!comStream || !outputBuffer) return E_FAIL;

        // Seek to start
        LARGE_INTEGER li = { 0 };
        ULARGE_INTEGER newPos;
        HRESULT hr = comStream->Seek(li, STREAM_SEEK_SET, &newPos);
        if (FAILED(hr)) return hr;

        // Get stream size
        STATSTG stat = {};
        hr = comStream->Stat(&stat, STATFLAG_NONAME);
        if (FAILED(hr)) return hr;

        ULONGLONG streamSize = stat.cbSize.QuadPart;
        if (streamSize <= sizeof(WAVEFORMATEX)) return S_FALSE; // Only header

        // Read WAV header
        std::vector<BYTE> wavHeader(sizeof(WAVEFORMATEX) + 8); // RIFF + fmt + data chunk headers
        ULONG bytesRead = 0;
        hr = comStream->Read(wavHeader.data(), (ULONG)wavHeader.size(), &bytesRead);
        if (FAILED(hr) || bytesRead != wavHeader.size()) return hr;

        // Parse WAV to find data chunk
        // Simplified: assume standard PCM WAV format
        const BYTE* ptr = wavHeader.data();
        // Skip RIFF header (12 bytes)
        ptr += 12;
        // Find 'fmt ' chunk
        while (ptr < wavHeader.data() + wavHeader.size() - 8)
        {
            DWORD chunkID = *(DWORD*)ptr;
            DWORD chunkSize = *(DWORD*)(ptr + 4);
            if (chunkID == 0x20746D66) // 'fmt '
            {
                ptr += 8 + chunkSize;
                break;
            }
            ptr += 8 + chunkSize;
        }
        // Find 'data' chunk
        while (ptr < wavHeader.data() + wavHeader.size() - 8)
        {
            DWORD chunkID = *(DWORD*)ptr;
            DWORD chunkSize = *(DWORD*)(ptr + 4);
            if (chunkID == 0x61746164) // 'data'
            {
                ptr += 8;
                break;
            }
            ptr += 8 + chunkSize;
        }

        // Read audio data
        ULONGLONG dataSize = streamSize - (ptr - wavHeader.data());
        int numSamples = (int)(dataSize / (waveFormat.nBlockAlign));
        int numChannels = waveFormat.nChannels;

        outputBuffer->setSize(numChannels, numSamples);
        outputBuffer->clear();

        std::vector<short> pcmBuffer(numSamples * numChannels);
        hr = comStream->Read(pcmBuffer.data(), (ULONG)(numSamples * numChannels * sizeof(short)), &bytesRead);
        if (FAILED(hr)) return hr;

        // Convert to float
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* out = outputBuffer->getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                out[i] = pcmBuffer[i * numChannels + ch] / 32768.0f;
            }
        }

        if (progressCallback) progressCallback(1.0f);
        return S_OK;
    }
};

WindowsTTS::WindowsTTS() : pimpl(std::make_unique<Impl>()) {}
WindowsTTS::~WindowsTTS() { release(); }

void WindowsTTS::prepare(double sampleRate)
{
    pimpl->sampleRate = sampleRate;
    pimpl->waveFormat.nSamplesPerSec = (DWORD)sampleRate;
    pimpl->waveFormat.nAvgBytesPerSec = pimpl->waveFormat.nSamplesPerSec * pimpl->waveFormat.nBlockAlign;
    
    if (!pimpl->initialized)
    {
        pimpl->initialized = SUCCEEDED(pimpl->initialize());
    }
}

void WindowsTTS::release()
{
    if (pimpl->initialized)
    {
        pimpl->cleanup();
        pimpl->initialized = false;
    }
}

bool WindowsTTS::speak(const juce::String& text, int voiceIndex, float rate, float pitch, float volume,
                       juce::AudioBuffer<float>& outputBuffer, std::function<void(float)> progressCallback)
{
    if (!pimpl->initialized) return false;
    
    pimpl->outputBuffer = &outputBuffer;
    pimpl->progressCallback = progressCallback;
    pimpl->currentText = text;

    HRESULT hr = pimpl->speakToMemory(text, voiceIndex, rate, pitch, volume);
    pimpl->outputBuffer = nullptr;
    pimpl->progressCallback = nullptr;

    // Apply pitch shift post-generation if needed
    if (pitch != 1.0f && outputBuffer.getNumSamples() > 0)
    {
        // Simple resampling for pitch (placeholder - use proper pitch shift in FX chain)
        // This is just a stub; real pitch shifting happens in the FX chain
    }

    return SUCCEEDED(hr);
}

juce::StringArray WindowsTTS::getAvailableVoices()
{
    return pimpl->getVoiceNames();
}

juce::String WindowsTTS::getVoiceName(int index)
{
    auto names = pimpl->getVoiceNames();
    return index >= 0 && index < names.size() ? names[index] : "Unknown";
}

bool WindowsTTS::isAvailable() const
{
    return pimpl->initialized;
}

#endif // JUCE_WINDOWS