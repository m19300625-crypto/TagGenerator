#include "TTSEngine.h"

#ifdef JUCE_WINDOWS
#include "WindowsTTS.cpp"
#endif

#ifdef JUCE_MAC
#import "MacOSTTS.mm"
#endif

// ============================================================================
// Factory Implementation
// ============================================================================
std::unique_ptr<TTSEngine> TTSEngine::create()
{
#ifdef JUCE_WINDOWS
    auto tts = std::make_unique<WindowsTTS>();
    if (tts->isAvailable())
        return tts;
#endif

#ifdef JUCE_MAC
    auto tts = std::make_unique<MacOSTTS>();
    if (tts->isAvailable())
        return tts;
#endif

    // Fallback
    return std::make_unique<DummyTTS>();
}