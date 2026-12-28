// PluginProcessor.cpp - REV100 VST3 (Windows) - bez MIDI
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

REV100AudioProcessor::REV100AudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "REV100State", createParameterLayout())
{
    // MIDI calkowicie wylaczone: brak szyny MIDI, acceptsMidi()==false,
    // NEEDS_MIDI_INPUT=FALSE w CMake.
    apvts.addParameterListener("presetNumber", this);
    requestedPreset.store(88);
    updatePresetKnobs(88);
    currentPreset = 88;
}

REV100AudioProcessor::~REV100AudioProcessor() {
    apvts.removeParameterListener("presetNumber", this);
}

juce::AudioProcessorValueTreeState::ParameterLayout REV100AudioProcessor::createParameterLayout() {
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;
    params.push_back(std::make_unique<AudioParameterFloat>(ParameterID("inputLevel",1), "INPUT LEVEL", 0.f, 1.f, 0.8f));
    params.push_back(std::make_unique<AudioParameterFloat>(ParameterID("mixBalance",1), "MIX BALANCE", 0.f, 1.f, 0.35f));
    params.push_back(std::make_unique<AudioParameterFloat>(ParameterID("delayParam",1), "DELAY", 0.f, 1.f, 0.5f));
    params.push_back(std::make_unique<AudioParameterFloat>(ParameterID("decayParam",1), "DECAY", 0.f, 1.f, 0.55f));
    params.push_back(std::make_unique<AudioParameterFloat>(ParameterID("levelParam",1), "LEVEL", 0.f, 1.f, 0.65f));
    params.push_back(std::make_unique<AudioParameterInt>(ParameterID("presetNumber",1), "PROGRAM", 1, 99, 88));
    params.push_back(std::make_unique<AudioParameterBool>(ParameterID("bypass",1), "BYPASS", false));
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto& prm : params) layout.add (std::move (prm));
    return layout;
}

// ---------------------------------------------------------------- presety
Rev100Preset REV100AudioProcessor::getEffectivePreset(int n) const {
    auto p = kRev100Presets[(size_t)juce::jlimit(1,99,n)-1];
    if (edited[(size_t)n-1].edited) {
        p.delayParam = edited[(size_t)n-1].delayParam;
        p.decayParam = edited[(size_t)n-1].decayParam;
        p.levelParam = edited[(size_t)n-1].levelParam;
    }
    return p;
}

void REV100AudioProcessor::setBypassed(bool b) {
    if (auto* p = apvts.getParameter("bypass"))
        p->setValueNotifyingHost(b ? 1.f : 0.f);
}

float REV100AudioProcessor::getKnobValue(const char* id) const {
    auto* v = apvts.getRawParameterValue(id);
    return v ? v->load() : 0.f;
}

// ustawia galki DELAY/DECAY/LEVEL wartosciami presetu (bez zmiany samego presetu)
void REV100AudioProcessor::updatePresetKnobs(int n) {
    const auto p = getEffectivePreset(n);
    auto setParam = [this](const char* id, float value) {
        if (auto* pr = apvts.getParameter(id))
            pr->setValueNotifyingHost(apvts.getParameterRange(id).convertTo0to1(value));
    };
    setParam("delayParam", p.delayParam);
    setParam("decayParam", p.decayParam);
    setParam("levelParam", p.levelParam);
}

void REV100AudioProcessor::setCurrentPreset(int n) {
    n = juce::jlimit(1, 99, n);
    currentPreset = n;

    updatingPreset = true;
    updatePresetKnobs(n);
    if (auto* pr = apvts.getParameter("presetNumber"))
        pr->setValueNotifyingHost(apvts.getParameterRange("presetNumber").convertTo0to1((float)n));
    updatingPreset = false;

    requestedPreset.store(n);
}

// wywolywane, gdy host/DAW automatyzuje lub przywraca parametr PROGRAM
void REV100AudioProcessor::parameterChanged(const juce::String& parameterID, float newValue) {
    if (updatingPreset || parameterID != "presetNumber") return;

    const int n = juce::jlimit(1, 99, juce::roundToInt(newValue));
    if (n == currentPreset) return;

    currentPreset = n;
    updatingPreset = true;
    updatePresetKnobs(n);     // galki pokazuja wartosci nowego presetu
    updatingPreset = false;
    requestedPreset.store(n); // audio thread zaladuje preset w nastepnym bloku
}

void REV100AudioProcessor::savePresetToCurrentSlot() {
    auto* d = apvts.getRawParameterValue("delayParam");
    auto* c = apvts.getRawParameterValue("decayParam");
    auto* l = apvts.getRawParameterValue("levelParam");
    edited[(size_t)currentPreset-1].edited = true;
    edited[(size_t)currentPreset-1].delayParam = d ? d->load() : 0.3f;
    edited[(size_t)currentPreset-1].decayParam = c ? c->load() : 0.5f;
    edited[(size_t)currentPreset-1].levelParam = l ? l->load() : 0.6f;
    storeArmed.store(false);
}

void REV100AudioProcessor::resetPresetToFactory(int n) {
    edited[(size_t)juce::jlimit(1,99,n)-1] = EditedPreset{};
    if (n == currentPreset) {
        updatingPreset = true;
        updatePresetKnobs(n);
        updatingPreset = false;
        requestedPreset.store(n);
    }
}

// Buduje parametry DSP. Wywolywane TYLKO na watku audio:
//  - dane stale presetu czytane z tablicy const,
//  - wartosci galk z atomowych parametrow APVTS,
//  - bez alokacji (brak juce::String, brak kontenerow).
void REV100AudioProcessor::loadPresetIntoDSP(int n) {
    const auto& p = kRev100Presets[(size_t)juce::jlimit(1,99,n)-1];

    Rev100Params rp;
    auto val = [this](const char* id, float def) {
        auto* v = apvts.getRawParameterValue(id);
        return v ? v->load() : def;
    };
    rp.inputLevel = val("inputLevel", 0.8f);
    rp.mixBalance = val("mixBalance", 0.35f);
    rp.delayParam = val("delayParam", p.delayParam);
    rp.decayParam = val("decayParam", p.decayParam);
    rp.levelParam = val("levelParam", p.levelParam);
    rp.preDelayMs = p.preDelayMs;
    rp.reverbTime = p.reverbTime;
    rp.damping = p.damping;
    rp.gate = p.gate;
    rp.feedback = p.feedback;
    rp.delayMs = p.delayMs;
    rp.modDepth = p.modDepth;
    rp.modSpeed = p.modSpeed;
    rp.modType = p.modType;
    rp.delayMode = p.delayMode;
    rp.width = p.width;

    // kategorie wynikaja wprost z numeru programu (bez parsowania stringow)
    rp.isGate     = (n >= 41 && n <= 50);
    rp.isDelay    = (n >= 51 && n <= 60);
    rp.isDelayRev = (n >= 61 && n <= 70);
    rp.isModRev   = (n >= 71);

    dsp.setParams(rp);
}

// ---------------------------------------------------------------- audio
void REV100AudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    deviceSampleRate = (float)sampleRate;
    dsp.prepare(sampleRate, 2);
    appliedPreset = requestedPreset.load();
    loadPresetIntoDSP(appliedPreset);

    // bufor na sygnal suchy do crossfade'u bypassu — alokacja tylko tutaj (watek prepare)
    dryBuffer.setSize(2, juce::jmax(1, samplesPerBlock), false, true, false);
    bypassMix = isBypassed() ? 1.0f : 0.0f;
    peakL.store(0.f);
    peakR.store(0.f);
}

void REV100AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ignoreUnused(midiMessages); // brak MIDI
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() == 0 || n == 0) return;

    const bool bypassed = apvts.getRawParameterValue("bypass")->load() > 0.5f;

    juce::AudioBuffer<float> monoToStereo;
    juce::AudioBuffer<float>* work = &buffer;
    if (buffer.getNumChannels() == 1) {
        monoToStereo.setSize(2, n);
        monoToStereo.copyFrom(0, 0, buffer, 0, 0, n);
        monoToStereo.copyFrom(1, 0, buffer, 0, 0, n);
        work = &monoToStereo;
    }

    // preset zadany przez GUI/hosta + biezace wartosci galk (bez alokacji, bez String)
    const int want = requestedPreset.load();
    if (want != appliedPreset) appliedPreset = want;
    loadPresetIntoDSP(appliedPreset);

    // kopia wejscia do crossfade'u bypassu (tylko gdy bufor sie zgadza)
    const bool canFade = dryBuffer.getNumSamples() >= n;
    if (canFade) {
        for (int ch = 0; ch < 2; ++ch)
            dryBuffer.copyFrom(ch, 0, *work, ch, 0, n);
    }

    // silnik liczy ZAWSZE (ogon pogłosu zyje po wlaczeniu BYPASS)
    dsp.process(*work);

    // --- bezklikowy bypass: ramp 0/1 w ~25 ms ---
    const float target = bypassed ? 1.0f : 0.0f;
    const float step = 1.0f / juce::jmax(1.0f, 0.025f * deviceSampleRate);
    if (canFade) {
        auto* wl = work->getWritePointer(0);
        auto* wr = work->getWritePointer(1);
        auto* dl = dryBuffer.getReadPointer(0);
        auto* dr = dryBuffer.getReadPointer(1);
        for (int i = 0; i < n; ++i) {
            if (bypassMix < target)      bypassMix = juce::jmin(target, bypassMix + step);
            else if (bypassMix > target) bypassMix = juce::jmax(target, bypassMix - step);
            const float p = bypassMix;
            wl[i] = dl[i] + (wl[i] - dl[i]) * (1.0f - p);
            wr[i] = dr[i] + (wr[i] - dr[i]) * (1.0f - p);
        }
    } else {
        bypassMix = target;
    }

    // --- miernik PEAK: atak natychmiastowy, opadanie ~350 ms (czytane przez GUI) ---
    const float magL = work->getMagnitude(0, 0, n);
    const float magR = work->getMagnitude(1, 0, n);
    const float fall = std::exp(-(float) n / juce::jmax(1.0f, 0.350f * deviceSampleRate));
    peakL.store(juce::jmax(magL, peakL.load() * fall));
    peakR.store(juce::jmax(magR, peakR.load() * fall));

    if (work != &buffer) buffer.copyFrom(0, 0, monoToStereo, 0, 0, n);
}

// ---------------------------------------------------------------- stan
void REV100AudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::MemoryOutputStream stream(destData, false);
    auto tree = apvts.copyState();
    if (!tree.isValid()) return;

    for (int i = 0; i < 99; ++i) if (edited[i].edited) {
        juce::ValueTree child("EditedPreset");
        child.setProperty("n", i+1, nullptr);
        child.setProperty("d", edited[i].delayParam, nullptr);
        child.setProperty("c", edited[i].decayParam, nullptr);
        child.setProperty("l", edited[i].levelParam, nullptr);
        tree.addChild(child, -1, nullptr);
    }
    tree.writeToStream(stream);
}

void REV100AudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    auto state = juce::ValueTree::readFromData(data, (size_t)sizeInBytes);
    if (!state.isValid()) return;

    apvts.replaceState(state);
    for (int i = 0; i < state.getNumChildren(); ++i) {
        auto child = state.getChild(i);
        if (!child.hasType("EditedPreset")) continue;
        const int n = (int)child.getProperty("n", 0);
        if (n >= 1 && n <= 99) {
            edited[n-1].edited = true;
            edited[n-1].delayParam = (float)child.getProperty("d", 0.3);
            edited[n-1].decayParam = (float)child.getProperty("c", 0.5);
            edited[n-1].levelParam = (float)child.getProperty("l", 0.6);
        }
    }

    currentPreset = juce::jlimit(1, 99, (int)apvts.getRawParameterValue("presetNumber")->load());
    requestedPreset.store(currentPreset);
    appliedPreset = -1; // wymus ponowne zaladowanie w processBlock
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new REV100AudioProcessor();
}
