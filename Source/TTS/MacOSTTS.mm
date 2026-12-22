#ifdef JUCE_MAC

#import "TTSEngine.h"
#import <AVFoundation/AVFoundation.h>
#import <Foundation/Foundation.h>

// ============================================================================
// macOS Speech Synthesis Implementation
// ============================================================================
@interface MacOSTTSImpl : NSObject
{
    AVSpeechSynthesizer* synthesizer;
    AVSpeechUtterance* currentUtterance;
    AVAudioEngine* audioEngine;
    AVAudioPlayerNode* playerNode;
    AVAudioFile* outputFile;
    NSMutableData* audioData;
    AudioStreamBasicDescription outputFormat;
    
    juce::AudioBuffer<float>* outputBuffer;
    std::function<void(float)> progressCallback;
    juce::String currentText;
    bool isSpeaking;
    double sampleRate;
    dispatch_semaphore_t completionSemaphore;
}

- (instancetype)initWithSampleRate:(double)sr;
- (void)cleanup;
- (NSArray<AVSpeechSynthesisVoice*>*)availableVoices;
- (BOOL)setVoice:(NSInteger)index;
- (BOOL)setRate:(float)rate;
- (BOOL)setPitch:(float)pitch;
- (BOOL)setVolume:(float)volume;
- (BOOL)speakText:(NSString*)text 
         voiceIndex:(NSInteger)voiceIdx 
            rate:(float)rate 
            pitch:(float)pitch 
           volume:(float)volume 
      outputBuffer:(juce::AudioBuffer<float>*)buffer 
   progressCallback:(std::function<void(float)>)callback;

@end

@implementation MacOSTTSImpl

- (instancetype)initWithSampleRate:(double)sr
{
    self = [super init];
    if (self)
    {
        sampleRate = sr;
        isSpeaking = NO;
        
        // Setup audio engine for offline rendering
        audioEngine = [[AVAudioEngine alloc] init];
        playerNode = [[AVAudioPlayerNode alloc] init];
        [audioEngine attachNode:playerNode];
        
        // Output format: stereo, float32
        outputFormat.mSampleRate = sampleRate;
        outputFormat.mFormatID = kAudioFormatLinearPCM;
        outputFormat.mFormatFlags = kAudioFormatFlagIsFloat | kAudioFormatFlagIsPacked;
        outputFormat.mChannelsPerFrame = 2;
        outputFormat.mBitsPerChannel = 32;
        outputFormat.mBytesPerFrame = 8;
        outputFormat.mFramesPerPacket = 1;
        outputFormat.mBytesPerPacket = 8;
        
        // Create mixer connection
        AVAudioMixerNode* mixer = audioEngine.mainMixerNode;
        [audioEngine connect:playerNode to:mixer format:nil];
        
        // Prepare engine
        NSError* error = nil;
        [audioEngine prepare];
        if (![audioEngine startAndReturnError:&error])
        {
            NSLog(@"Audio engine start failed: %@", error);
        }
        
        completionSemaphore = dispatch_semaphore_create(0);
    }
    return self;
}

- (void)cleanup
{
    [audioEngine stop];
    [playerNode removeTapOnBus:0];
    [audioEngine disconnectNodeInput:playerNode];
    [audioEngine removeNode:playerNode];
    audioEngine = nil;
    playerNode = nil;
    synthesizer = nil;
    currentUtterance = nil;
    outputFile = nil;
    audioData = nil;
    dispatch_release(completionSemaphore);
}

- (NSArray<AVSpeechSynthesisVoice*>*)availableVoices
{
    return [AVSpeechSynthesisVoice speechVoices];
}

- (BOOL)setVoice:(NSInteger)index
{
    auto voices = [self availableVoices];
    if (index >= 0 && index < voices.count)
    {
        if (currentUtterance)
        {
            currentUtterance.voice = voices[index];
        }
        return YES;
    }
    return NO;
}

- (BOOL)setRate:(float)rate
{
    if (currentUtterance)
    {
        // AVSpeech rate: 0.0 - 1.0 (default ~0.5)
        currentUtterance.rate = rate * 0.5f; // Map 0.5-2.0 to 0.25-1.0
        currentUtterance.rate = MAX(0.0f, MIN(1.0f, currentUtterance.rate));
        return YES;
    }
    return NO;
}

- (BOOL)setPitch:(float)pitch
{
    if (currentUtterance)
    {
        // AVSpeech pitch: 0.5 - 2.0
        currentUtterance.pitchMultiplier = pitch;
        currentUtterance.pitchMultiplier = MAX(0.5f, MIN(2.0f, currentUtterance.pitchMultiplier));
        return YES;
    }
    return NO;
}

- (BOOL)setVolume:(float)volume
{
    if (currentUtterance)
    {
        currentUtterance.volume = volume;
        return YES;
    }
    return NO;
}

- (BOOL)speakText:(NSString*)text 
         voiceIndex:(NSInteger)voiceIdx 
            rate:(float)rate 
            pitch:(float)pitch 
           volume:(float)volume 
      outputBuffer:(juce::AudioBuffer<float>*)buffer 
   progressCallback:(std::function<void(float)>)callback
{
    @autoreleasepool
    {
        outputBuffer = buffer;
        progressCallback = callback;
        isSpeaking = YES;
        
        // Create utterance
        currentUtterance = [[AVSpeechUtterance alloc] initWithString:text];
        [self setVoice:voiceIndex];
        [self setRate:rate];
        [self setPitch:pitch];
        [self setVolume:volume];
        
        // Create synthesizer
        synthesizer = [[AVSpeechSynthesizer alloc] init];
        
        // Setup delegate for progress
        // Note: AVSpeechSynthesizerDelegate doesn't give fine-grained progress
        // We'll use a timer for rough progress
        
        // For offline rendering, we need to capture audio output
        // This is complex with AVSpeechSynthesizer - it plays to audio device
        // Workaround: Use NSSpeechSynthesizer with audio file output
        
        // Actually, let's use the simpler NSSpeechSynthesizer approach
        // which can write to AIFF file, then we read it back
        return [self speakWithNSSpeechSynthesizer:text voiceIndex:voiceIdx rate:rate pitch:pitch volume:volume];
    }
}

- (BOOL)speakWithNSSpeechSynthesizer:(NSString*)text 
                            voiceIndex:(NSInteger)voiceIdx 
                               rate:(float)rate 
                               pitch:(float)pitch 
                              volume:(float)volume
{
    // NSSpeechSynthesizer can write to file
    NSSpeechSynthesizer* synth = [[NSSpeechSynthesizer alloc] init];
    if (!synth) return NO;
    
    auto voices = [NSSpeechSynthesizer availableVoices];
    if (voiceIdx >= 0 && voiceIdx < voices.count)
    {
        [synth setVoice:voices[voiceIdx]];
    }
    
    // Rate: words per minute (default ~175)
    [synth setRate:rate * 175.0f];
    
    // Volume
    [synth setVolume:volume];
    
    // Pitch not directly supported in NSSpeechSynthesizer
    
    // Create temp file
    NSString* tempPath = [NSTemporaryDirectory() stringByAppendingPathComponent:@"tts_output.aiff"];
    NSURL* fileURL = [NSURL fileURLWithPath:tempPath];
    [[NSFileManager defaultManager] removeItemAtPath:tempPath error:nil];
    
    // Start speaking to file
    [synth startSpeakingString:text toURL:fileURL];
    
    // Wait for completion with progress updates
    NSDate* startDate = [NSDate date];
    while ([synth isSpeaking])
    {
        [NSThread sleepForTimeInterval:0.05];
        
        if (progressCallback)
        {
            // Estimate progress based on time (rough)
            float elapsed = [startDate timeIntervalSinceNow] * -1.0f;
            float estimatedDuration = [text length] * 0.05f; // rough estimate
            float prog = MIN(1.0f, elapsed / MAX(0.1f, estimatedDuration));
            progressCallback(prog);
        }
    }
    
    // Read the generated AIFF file
    BOOL success = [self readAudioFile:fileURL];
    
    // Cleanup
    [[NSFileManager defaultManager] removeItemAtPath:tempPath error:nil];
    
    if (progressCallback) progressCallback(1.0f);
    isSpeaking = NO;
    
    return success;
}

- (BOOL)readAudioFile:(NSURL*)fileURL
{
    NSError* error = nil;
    outputFile = [[AVAudioFile alloc] initForReading:fileURL error:&error];
    if (!outputFile || error)
    {
        NSLog(@"Failed to read audio file: %@", error);
        return NO;
    }
    
    AVAudioFormat* format = outputFile.processingFormat;
    AVAudioFrameCount frameCount = outputFile.length;
    int numChannels = format.channelCount;
    
    // Resize output buffer
    outputBuffer->setSize(numChannels, (int)frameCount);
    outputBuffer->clear();
    
    // Read into buffer
    AVAudioPCMBuffer* pcmBuffer = [[AVAudioPCMBuffer alloc] initWithPCMFormat:format frameCapacity:frameCount];
    pcmBuffer.frameLength = frameCount;
    
    [outputFile readIntoBuffer:pcmBuffer error:&error];
    if (error)
    {
        NSLog(@"Failed to read buffer: %@", error);
        return NO;
    }
    
    // Copy to JUCE buffer
    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* src = (float*)pcmBuffer.floatChannelData[ch];
        float* dst = outputBuffer->getWritePointer(ch);
        for (AVAudioFrameCount i = 0; i < frameCount; ++i)
        {
            dst[i] = src[i];
        }
    }
    
    return YES;
}

@end

// ============================================================================
// MacOSTTS Wrapper
// ============================================================================
struct MacOSTTS::Impl
{
    MacOSTTSImpl* objcImpl = nullptr;
    double sampleRate = 44100.0;
    bool initialized = false;
};

MacOSTTS::MacOSTTS() : pimpl(std::make_unique<Impl>()) {}
MacOSTTS::~MacOSTTS() { release(); }

void MacOSTTS::prepare(double sampleRate)
{
    pimpl->sampleRate = sampleRate;
    if (!pimpl->initialized)
    {
        pimpl->objcImpl = [[MacOSTTSImpl alloc] initWithSampleRate:sampleRate];
        pimpl->initialized = (pimpl->objcImpl != nil);
    }
}

void MacOSTTS::release()
{
    if (pimpl->initialized && pimpl->objcImpl)
    {
        [pimpl->objcImpl cleanup];
        pimpl->objcImpl = nil;
        pimpl->initialized = false;
    }
}

bool MacOSTTS::speak(const juce::String& text, int voiceIndex, float rate, float pitch, float volume,
                     juce::AudioBuffer<float>& outputBuffer, std::function<void(float)> progressCallback)
{
    if (!pimpl->initialized || !pimpl->objcImpl) return false;
    
    NSString* nsText = [NSString stringWithUTF8String:text.toUTF8()];
    BOOL success = [pimpl->objcImpl speakText:nsText 
                                   voiceIndex:voiceIndex 
                                      rate:rate 
                                      pitch:pitch 
                                     volume:volume 
                                outputBuffer:&outputBuffer 
                             progressCallback:progressCallback];
    return success == YES;
}

juce::StringArray MacOSTTS::getAvailableVoices()
{
    juce::StringArray names;
    if (pimpl->initialized && pimpl->objcImpl)
    {
        auto voices = [pimpl->objcImpl availableVoices];
        for (auto voice : voices)
        {
            names.add(juce::String([voice name].UTF8String));
        }
    }
    if (names.isEmpty()) names.add("Default Voice");
    return names;
}

juce::String MacOSTTS::getVoiceName(int index)
{
    auto names = getAvailableVoices();
    return index >= 0 && index < names.size() ? names[index] : "Unknown";
}

bool MacOSTTS::isAvailable() const
{
    return pimpl->initialized;
}

#endif // JUCE_MAC