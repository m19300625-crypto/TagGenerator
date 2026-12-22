#include <JuceHeader.h>

class TagProcessor : public juce::AudioProcessor
{
public:
    TagProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true))
    {
        add (pitch,  "pitch",  "Pitch (semitons)", -12.0f, 12.0f, -3.0f);
        add (drive,  "drive",  "Distorcao", 0.0f, 1.0f, 0.2f);
        add (echo,   "echo",   "Delay", 0.0f, 0.8f, 0.3f);
        add (reverb, "reverb", "Reverb", 0.0f, 1.0f, 0.25f);
    }

    // Gera a voz com o TTS do Windows (via PowerShell) e carrega o WAV
    juce::String generate (const juce::String& newText)
    {
        text = newText;
        if (text.trim().isEmpty()) return "Escreve o texto da tag.";

        juce::TemporaryFile txt (".txt"), wav (".wav"), script (".ps1");
        txt.getFile().replaceWithText (text, true, true);
        script.getFile().replaceWithText (
            "param($t, $w)\n"
            "Add-Type -AssemblyName System.Speech\n"
            "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer\n"
            "$s.SetOutputToWaveFile($w)\n"
            "$s.Speak((Get-Content -Raw -Encoding UTF8 -LiteralPath $t))\n"
            "$s.Dispose()\n");

        juce::ChildProcess ps;
        juce::StringArray cmd { "powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File",
                                script.getFile().getFullPathName(), txt.getFile().getFullPathName(),
                                wav.getFile().getFullPathName() };
        if (! ps.start (cmd) || ! ps.waitForProcessToFinish (20000)) return "O TTS do Windows falhou.";
        return load (wav.getFile()) ? "Pronto. Toca uma nota MIDI ou carrega em Ouvir." : "Nao foi gerado audio.";
    }

    bool load (const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (file));
        if (r == nullptr || r->lengthInSamples < 2) return false;
        juce::AudioBuffer<float> b (1, (int) r->lengthInSamples);
        r->read (&b, 0, b.getNumSamples(), 0, true, false);
        const juce::SpinLock::ScopedLockType l (lock);
        voice = std::move (b);
        voiceRate = r->sampleRate;
        pos = -1.0;
        return true;
    }

    void play() { trigger = true; }

    void prepareToPlay (double sr, int) override
    {
        rate = sr;
        line.setSize (1, (int) (sr * 0.3) + 1);
        line.clear();
        linePos = 0;
        verb.setSampleRate (sr);
        verb.reset();
    }
    void releaseResources() override {}

    void processBlock (juce::AudioBuffer<float>& out, juce::MidiBuffer& midi) override
    {
        juce::ScopedNoDenormals noDenormals;
        out.clear();
        for (const auto m : midi)
            if (m.getMessage().isNoteOn()) trigger = true;

        const juce::SpinLock::ScopedTryLockType l (lock);
        if (! l.isLocked()) return;
        if (trigger.exchange (false) && voice.getNumSamples() > 1) pos = 0.0;

        const double step = voiceRate / rate * std::pow (2.0, pitch->get() / 12.0);
        const float gain = 1.0f + drive->get() * 15.0f;
        auto* left = out.getWritePointer (0);
        auto* d = line.getWritePointer (0);

        for (int i = 0; i < out.getNumSamples(); ++i)
        {
            float x = 0.0f;
            if (pos >= 0.0)
            {
                const int n = (int) pos;
                if (n + 1 < voice.getNumSamples())
                {
                    const float f = (float) (pos - n);
                    x = voice.getSample (0, n) * (1.0f - f) + voice.getSample (0, n + 1) * f;
                    pos += step;
                }
                else pos = -1.0;
            }
            x = std::tanh (x * gain) / std::tanh (gain);
            const float y = x + d[linePos] * echo->get();
            d[linePos] = y;
            linePos = (linePos + 1) % line.getNumSamples();
            left[i] = y * 0.8f;
        }

        juce::Reverb::Parameters p;
        p.wetLevel = reverb->get() * 0.5f;
        p.dryLevel = 1.0f - reverb->get() * 0.5f;
        verb.setParameters (p);
        if (out.getNumChannels() > 1)
        {
            out.copyFrom (1, 0, out, 0, 0, out.getNumSamples());
            verb.processStereo (left, out.getWritePointer (1), out.getNumSamples());
        }
        else verb.processMono (left, out.getNumSamples());
    }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TagGenerator"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& dest) override
    {
        juce::XmlElement xml ("TAG");
        xml.setAttribute ("text", text);
        for (auto* p : { pitch, drive, echo, reverb }) xml.setAttribute (p->paramID, (double) p->get());
        copyXmlToBinary (xml, dest);
    }
    void setStateInformation (const void* data, int size) override
    {
        if (auto xml = getXmlFromBinary (data, size))
        {
            text = xml->getStringAttribute ("text");
            for (auto* p : { pitch, drive, echo, reverb })
                *p = (float) xml->getDoubleAttribute (p->paramID, p->get());
        }
    }

    juce::String text;
    juce::AudioParameterFloat *pitch, *drive, *echo, *reverb;

private:
    void add (juce::AudioParameterFloat*& p, const char* id, const char* name, float lo, float hi, float def)
    {
        addParameter (p = new juce::AudioParameterFloat (juce::ParameterID { id, 1 }, name, lo, hi, def));
    }

    juce::SpinLock lock;
    juce::AudioBuffer<float> voice, line;
    juce::Reverb verb;
    std::atomic<bool> trigger { false };
    double voiceRate = 22050.0, rate = 44100.0, pos = -1.0;
    int linePos = 0;
};

class TagEditor : public juce::AudioProcessorEditor
{
public:
    explicit TagEditor (TagProcessor& t) : AudioProcessorEditor (t), proc (t), params (t)
    {
        input.setText (proc.text);
        input.setTextToShowWhenEmpty ("Escreve a tag aqui...", juce::Colours::grey);
        make.onClick = [this]
        {
            status.setText (proc.generate (input.getText()), juce::dontSendNotification);
        };
        hear.onClick = [this] { proc.play(); };
        for (auto* c : std::initializer_list<juce::Component*> { &input, &make, &hear, &status, &params })
            addAndMakeVisible (c);
        setSize (440, 300);
    }
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1b1b22)); }
    void resized() override
    {
        auto r = getLocalBounds().reduced (10);
        input.setBounds (r.removeFromTop (32));
        auto row = r.removeFromTop (42).reduced (0, 5);
        make.setBounds (row.removeFromLeft (row.getWidth() / 2).reduced (3, 0));
        hear.setBounds (row.reduced (3, 0));
        status.setBounds (r.removeFromTop (24));
        params.setBounds (r);
    }
private:
    TagProcessor& proc;
    juce::TextEditor input;
    juce::TextButton make { "Gerar voz" }, hear { "Ouvir" };
    juce::Label status;
    juce::GenericAudioProcessorEditor params;
};

juce::AudioProcessorEditor* TagProcessor::createEditor() { return new TagEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TagProcessor(); }
