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

    // 99 programow fabrycznych + presety uzytkownika, widoczne takze w liscie programow DAW
    int getNumPrograms() override { return getTotalPresets(); }
    int getCurrentProgram() override { return currentPreset - 1; }
    void setCurrentProgram(int index) override { setCurrentPreset(index + 1); }
    const juce::String getProgramName(int index) override {
        const int number = index + 1;
        if (index < 0 || number > getTotalPresets()) return {};
        return presetLabel(number) + " " + getPresetDisplayName(number);
    }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    // --- presety ---
    // 1..99  = programy FABRYCZNE (Presets.h) - TYLKO DO ODCZYTU, nigdy nie sa nadpisywane
    // 100..  = presety UZYTKOWNIKA (U1..U99, domyslna nazwa "USER PRESET")
    int getCurrentPreset() const { return currentPreset; }   // 1..getTotalPresets()
    void setCurrentPreset(int n);                            // laduje preset (fabryczny lub uzytkownika)
    int  saveUserPreset();                                   // STORE / + SAVE PRESET: zapis jako preset uzytkownika
    void resetPreset(int n);                                 // RESET: wartosci zapisane w slocie (fabryczne / uzytkownika)
    Rev100Preset getEffectivePreset(int n) const;             // tylko watek message

    // --- presety uzytkownika ---
    static constexpr int kMaxUserPresets = 99;                // U1..U99
    static constexpr int kMaxPreset = 99 + kMaxUserPresets;   // 198

    int  getNumUserPresets() const { return (int) userPresets.size(); }
    int  getTotalPresets()   const { return 99 + (int) userPresets.size(); }
    bool isUserPreset(int n) const { return n > 99; }
    juce::String getUserPresetName(int number) const;         // number 100..
    bool renameUserPreset(int number, const juce::String& name);   // tylko presety uzytkownika
    juce::String getPresetDisplayName(int number) const;      // nazwa do GUI (preset uzytkownika / fabryczna)

    // skrot trybu dla numeru programu: 1-20 REVERB, 21-40 STEREO REV, 41-50 GATE REV,
    // 51-60 DELAY, 61-70 DLY/REV, 71-99 MOD/REV  (tak jak legenda na panelu)
    static juce::String categoryTag (int factoryNumber);
    // domyslna nazwa presetu uzytkownika zapisywanego z programu factoryNumber
    static juce::String defaultUserName (int factoryNumber);
    static juce::String presetLabel(int number);              // "07" dla fabrycznych, "U1" dla uzytkownika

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

private:
    // presety uzytkownika - WYLACZNIE watek message (audio czyta tylko parametry APVTS)
    struct UserPreset
    {
        juce::String name;                 // np. "USER DLY/REV"
        int   base = 1;                    // program fabryczny, z ktorego zapisano (1..99) - TRYB pracy
        float delayParam = 0.3f, decayParam = 0.5f, levelParam = 0.6f;
    };
    std::vector<UserPreset> userPresets;

    int currentPreset = 1;                                    // watek message (GUI)
    std::atomic<int> requestedPreset{1};                      // preset do zaladowania na watku audio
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
