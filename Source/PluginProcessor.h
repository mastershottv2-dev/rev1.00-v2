// PluginProcessor.h - REV100 VST3 (Windows) - bez MIDI, bez playera probek
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Presets.h"
#include "DSP.h"

class REV100AudioProcessor : public juce::AudioProcessor,
                             private juce::AudioProcessorValueTreeState::Listener
{
public:
    REV100AudioProcessor();
    ~REV100AudioProcessor() override;

    const juce::String getName() const override { return "REV100"; }
    bool acceptsMidi() const override { return false; } // MIDI calkowicie wylaczone
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override {
        return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
            || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
    }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // 99 fabrycznych programow widocznych takze na liscie programow w DAW
    int getNumPrograms() override { return 99; }
    int getCurrentProgram() override { return currentPreset - 1; }
    void setCurrentProgram(int index) override { setCurrentPreset(index + 1); }
    const juce::String getProgramName(int index) override {
        if (index < 0 || index >= 99) return {};
        return juce::String(index + 1).paddedLeft('0', 2) + " " + kRev100Presets[(size_t)index].name;
    }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // --- presety ---
    int getCurrentPreset() const { return currentPreset; }   // 1..99
    void setCurrentPreset(int n);                            // laduje preset (fabryczny lub zapisany)
    void savePresetToCurrentSlot();                          // STORE: zapis do biezacego slotu
    void resetPresetToFactory(int n);
    Rev100Preset getEffectivePreset(int n) const;             // tylko watek message
    bool isEdited(int n) const { return edited[n-1].edited; }

    // podglad parametrow dla GUI (watki message)
    float getKnobValue(const char* id) const;

    // BYPASS jako parametr (automatyzowalny w DAW)
    bool isBypassed() const {
        auto* v = apvts.getRawParameterValue("bypass");
        return v != nullptr && v->load() > 0.5f;
    }
    void setBypassed(bool b);

    // miernik PEAK dla GUI: szybki atak, wolne opadanie (~350 ms), czytane przez timer edytora
    std::atomic<float> peakL{0.f}, peakR{0.f};
    std::atomic<bool> storeArmed{false};

private:
    struct EditedPreset { bool edited = false; float delayParam = 0.3f, decayParam = 0.5f, levelParam = 0.6f; };
    std::array<EditedPreset, 99> edited{};

    int currentPreset = 88;                                   // watek message (GUI)
    std::atomic<int> requestedPreset{88};                     // preset do zaladowania na watku audio
    int appliedPreset = 0;                                    // ostatnio zastosowany (watek audio)

    Rev100DSP dsp;

    // --- bezklikowy BYPASS: silnik liczy dalej (ogon pogłosu nie jest ucinany),
    //     a wyjscie jest crossfade'owane z sygnalem suchym w ~25 ms ---
    juce::AudioBuffer<float> dryBuffer;      // kopia wejscia (alokowana w prepareToPlay)
    float bypassMix = 0.0f;                  // 0 = przetwarzanie, 1 = sucho

    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void updatePresetKnobs(int n);                            // ustawia galki wartosciami presetu
    void loadPresetIntoDSP(int n);
    bool updatingPreset = false;                              // ochrona przed rekurencja
    float deviceSampleRate = 44100.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(REV100AudioProcessor)
};
