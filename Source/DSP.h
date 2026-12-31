// DSP.h - Rev100DSP: silnik efektow REV100 (reverb / gate / delay / delay+reverb / mod+reverb)
// Struktura poglosu: 8 comb filtrow + 4 allpass (klasyczny schemat Schroedera/Freeverb),
// stereo rozstawienie przez inne strojenie linii dla kanalu L i P.
// Bez MIDI.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <array>
#include <vector>

// mapowanie: parametr presetu 0..1 <-> prog bramki w dBFS (szeroki zakres -42..-6 dB)
inline float rev100GateDbFromParam (float g)  { return -42.0f + juce::jlimit (0.0f, 1.0f, g) * 36.0f; }
inline float rev100GateParamFromDb (float db) { return juce::jlimit (0.0f, 1.0f, (db + 42.0f) / 36.0f); }

struct Rev100Params {
    float inputLevel = 0.8f;   // INPUT LEVEL
    float mixBalance = 0.35f;  // MIX BALANCE 0 = dry, 1 = wet
    float delayParam = 0.3f;   // galka DELAY
    float decayParam = 0.5f;   // galka DECAY
    float levelParam = 0.6f;   // galka LEVEL
    // parametry zapisane w presecie
    float preDelayMs = 20.f, reverbTime = 2.f, damping = 0.4f, gate = 0.3f;
    float gateThreshDb = -30.f;  // prog bramki GATE REVERB w dBFS (-42..-6)
    float feedback = 0.35f, delayMs = 250.f, modDepth = 0.4f, modSpeed = 0.4f;
    int modType = 0;   // 0 brak, 1 flange, 2 chorus, 3 symphonic, 4 tremolo, 5 pan
    int delayMode = 0; // 0 stereo, 1 ping-pong, 2 triplet, 3 mono, 4 doubler
    float width = 0.8f;
    bool isGate = false, isDelay = false, isDelayRev = false, isModRev = false;
};

class Rev100DSP {
public:
    void prepare(double sr, int /*channels*/) {
        sampleRate = sr;

        preDelay.assign((size_t)(sr * 0.30) + 8, 0.f);   prePos = 0;
        delayL.assign((size_t)(sr * 2.20) + 8, 0.f);     dPosL = 0;
        delayR.assign((size_t)(sr * 2.20) + 8, 0.f);     dPosR = 0;
        modDelay.assign((size_t)(sr * 0.06) + 8, 0.f);   modPos = 0;

        // strojenie linii pogłosu (w probkach @44.1 kHz) - Freeverb + rozstawienie stereo 23
        static const int combTune[8]   = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
        static const int apTune[4]     = { 556, 441, 341, 225 };
        const double scale = sr / 44100.0;
        for (int ch = 0; ch < 2; ++ch) {
            const int spread = (ch == 1 ? 23 : 0);
            for (int i = 0; i < 8; ++i) {
                int len = (int)std::lround((combTune[i] + spread) * scale);
                comb[ch][i].buf.assign((size_t)juce::jmax(16, len), 0.f);
                comb[ch][i].pos = 0;
                comb[ch][i].store = 0.f;
            }
            for (int i = 0; i < 4; ++i) {
                int len = (int)std::lround((apTune[i] + spread) * scale);
                allpass[ch][i].buf.assign((size_t)juce::jmax(8, len), 0.f);
                allpass[ch][i].pos = 0;
            }
        }
        lfoPhase = 0.f; env = 0.f; gateGain = 1.f; inputEnv = 0.f;
        smoothInit = false;                     // odswiez wartosci wygladzone przy 1. bloku
    }

    void setParams(const Rev100Params& p) { params = p; }

    void process(juce::AudioBuffer<float>& buffer) {
        const int n = buffer.getNumSamples();
        if (n == 0 || buffer.getNumChannels() < 2) return;
        auto* L = buffer.getWritePointer(0);
        auto* R = buffer.getWritePointer(1);

        // ---- mapowanie galk na parametry fizyczne (wg manualu, str. 6) ----
        const float preMs   = juce::jlimit(0.f, 200.f, params.preDelayMs + params.delayParam * 50.f);
        const float fbComb  = juce::jlimit(0.60f, 0.985f, 0.70f + params.decayParam * 0.28f);
        const float damp    = juce::jlimit(0.0f, 0.85f, params.damping * 0.8f + (1.f - params.decayParam) * 0.15f);
        const float delayFb = juce::jlimit(0.f, 0.88f, params.feedback * 0.8f + params.decayParam * 0.35f);
        const float dlyMs   = juce::jlimit(20.f, 1500.f, params.delayMs * (0.4f + params.delayParam * 1.8f));
        const float wetLvl  = params.levelParam;

        // --- wygladzanie miedzyblokowe (one-pole ~15 ms) ---
        // galki i MIX zmieniaja sie skokowo co blok -> bez tego slychac "zipper noise"
        const float kSmooth = 1.0f - std::exp (-1.0f / (float) juce::jmax (1.0, sampleRate * 0.015));
        if (! smoothInit)
        {
            inSm = params.inputLevel;  fbSm = fbComb;  dampSm = damp;
            dfbSm = delayFb;           wetSm = wetLvl; mixSm = params.mixBalance;
            smoothInit = true;
        }
        // kompensacja glosnosci: dluzszy poglos (wieksze sprzezenie) = mniejsza skala,
        // dzieki temu dlugie i krotkie pogłosy maja podobny poziom
        const float revGain = juce::jlimit(2.5f, 9.f, 7.f * std::sqrt((1.f - fbComb) / 0.30f));

        const int preLen = juce::jlimit(1, (int)preDelay.size() - 2, (int)(sampleRate * preMs * 0.001f));
        int dlyLenL = juce::jlimit(16, (int)delayL.size() - 2, (int)(sampleRate * dlyMs * 0.001f));
        int dlyLenR = dlyLenL;
        if (params.delayMode == 2) dlyLenR = juce::jlimit(16, (int)delayR.size() - 2, (int)(dlyLenL * 1.5f));
        if (params.delayMode == 4) { dlyLenL = (int)(sampleRate * 0.031f); dlyLenR = (int)(sampleRate * 0.019f); }

        const float lfoRate  = 0.08f + params.modSpeed * params.modSpeed * 6.5f;
        const float lfoDepth = params.modDepth * (params.modType == 1 ? 5.5f : 3.0f);

        const bool useReverb = !(params.isDelay && !params.isDelayRev && !params.isModRev);

        // prog bramki: dBFS -> amplituda; histereza 3 dB (otwarcie wyzej niz zamkniecie)
        const float thrOpen  = juce::jlimit (0.0005f, 0.5f, std::pow (10.0f, params.gateThreshDb * 0.05f));
        const float thrClose = thrOpen * 0.7079f;      // -3 dB


        for (int i = 0; i < n; ++i) {
            inSm  += (params.inputLevel - inSm)  * kSmooth;
            fbSm  += (fbComb           - fbSm)   * kSmooth;
            dampSm+= (damp             - dampSm) * kSmooth;
            dfbSm += (delayFb          - dfbSm)  * kSmooth;
            wetSm += (wetLvl           - wetSm)  * kSmooth;
            mixSm += (params.mixBalance- mixSm)  * kSmooth;

            const float inL = L[i] * inSm * 0.9f;
            const float inR = R[i] * inSm * 0.9f;
            const float mono = (inL + inR) * 0.5f;

            // --- pre-delay (mono) ---
            const float preOut = preDelay[(size_t)prePos];
            preDelay[(size_t)prePos] = mono;
            if (++prePos >= preLen) prePos = 0;

            // --- delay stereo ---
            const float dOutL = delayL[(size_t)dPosL];
            const float dOutR = delayR[(size_t)dPosR];
            float fbL = dOutL * dfbSm,   fbR = dOutR * dfbSm;
            if (params.delayMode == 1) std::swap(fbL, fbR);          // ping-pong
            if (params.delayMode == 3) fbR = fbL;                    // mono
            delayL[(size_t)dPosL] = inL + fbL;
            delayR[(size_t)dPosR] = inR + fbR;
            if (++dPosL >= dlyLenL) dPosL = 0;
            if (++dPosR >= dlyLenR) dPosR = 0;

            // --- poglos ---
            float revL = 0.f, revR = 0.f;
            if (useReverb) {
                const float revIn = preOut * 0.015f + mono * 0.006f; // stala skala wejscia jak w Freeverb
                for (int ch = 0; ch < 2; ++ch) {
                    float sum = 0.f;
                    for (int c = 0; c < 8; ++c) sum += processComb(comb[ch][c], revIn, fbSm, dampSm);
                    float ap = sum;
                    for (int a = 0; a < 4; ++a) ap = processAllpass(allpass[ch][a], ap);
                    if (ch == 0) revL = ap; else revR = ap;
                }
                // szerokosc stereo
                const float mid = (revL + revR) * 0.5f;
                revL = mid + (revL - mid) * (0.4f + params.width * 0.9f);
                revR = mid + (revR - mid) * (0.4f + params.width * 0.9f);
            }

            // --- modulacja ---
            lfoPhase += lfoRate / (float)sampleRate;
            if (lfoPhase >= 1.f) lfoPhase -= 1.f;
            const float lfo = std::sin(lfoPhase * juce::MathConstants<float>::twoPi);
            float modL = 0.f, modR = 0.f, gainL = 1.f, gainR = 1.f;
            if (params.modType >= 1 && params.modType <= 3) {
                const int curLen = juce::jlimit(8, (int)modDelay.size() - 2,
                                    (int)(sampleRate * (0.010f + (lfo * 0.5f + 0.5f) * lfoDepth * 0.001f)));
                const float mOut = modDelay[(size_t)modPos];
                modDelay[(size_t)modPos] = mono;
                modPos = (modPos + 1) % curLen;
                const float amt = params.modDepth * 0.55f;
                modL = mOut * amt;
                modR = mOut * amt * (params.modType == 3 ? 0.85f : 1.f);
            } else if (params.modType == 4) {
                const float t = 0.62f + 0.38f * lfo * params.modDepth;
                gainL = t; gainR = t;
            } else if (params.modType == 5) {
                const float p = lfo * params.modDepth;
                gainL = 1.f - juce::jmax(0.f, p);
                gainR = 1.f - juce::jmax(0.f, -p);
            }

            // --- bramka (GATE REVERB) z histereza 3 dB ---
            if (params.isGate) {
                const float lvl = std::abs(mono);
                inputEnv += (lvl - inputEnv) * 0.02f;   // sledzenie poziomu wejscia (~1 ms)
                // histereza: zamknieta otwiera sie powyzej thrOpen, otwarta zamyka ponizej thrClose
                const bool open = (gateGain > 0.5f) ? (inputEnv > thrClose) : (inputEnv > thrOpen);
                const float coeff = open ? 0.06f : 0.0015f;
                gateGain += ((open ? 1.f : 0.f) - gateGain) * coeff;
            }

            // --- skladanie sygnalu ---
            float wetSigL, wetSigR;
            if (!useReverb) {                              // DELAY
                wetSigL = dOutL;  wetSigR = dOutR;
                wetSigL *= wetSm;  wetSigR *= wetSm;
            } else if (params.isDelayRev) {                // DELAY + REVERB
                wetSigL = (dOutL * 0.55f + revL * revGain) * wetSm;
                wetSigR = (dOutR * 0.55f + revR * revGain) * wetSm;
            } else if (params.isModRev) {                  // MOD + REVERB
                wetSigL = (revL * revGain + modL) * gainL * wetSm;
                wetSigR = (revR * revGain + modR) * gainR * wetSm;
            } else {                                       // REVERB / GATE REVERB
                wetSigL = revL * revGain * wetSm * (params.isGate ? gateGain : 1.f);
                wetSigR = revR * revGain * wetSm * (params.isGate ? gateGain : 1.f);
            }

            const float dryGain = 1.f - mixSm * 0.9f;
            const float wetAmt  = mixSm * 1.15f;
            float outL = inL * dryGain + wetSigL * wetAmt;
            float outR = inR * dryGain + wetSigR * wetAmt;
            // miekki limiter - zabezpieczenie przed przesterowaniem przy dlugich pogłosach
            if (std::abs(outL) > 1.f) outL = std::tanh(outL);
            if (std::abs(outR) > 1.f) outR = std::tanh(outR);
            L[i] = outL;
            R[i] = outR;

            env = juce::jmax(env * 0.9995f, std::abs(L[i]) + std::abs(R[i]));
        }
    }

    float getPeak() const { return env; }

private:
    struct Comb {
        std::vector<float> buf; int pos = 0; float store = 0.f;
    };
    struct Allpass {
        std::vector<float> buf; int pos = 0;
    };

    static float processComb(Comb& c, float in, float feedback, float damp) {
        const float out = c.buf[(size_t)c.pos];
        c.store = out * (1.f - damp) + c.store * damp;      // filtr dolnoprzepustowy w petli
        c.buf[(size_t)c.pos] = in + c.store * feedback;
        if (++c.pos >= (int)c.buf.size()) c.pos = 0;
        return out;
    }
    static float processAllpass(Allpass& a, float in) {
        const float bufOut = a.buf[(size_t)a.pos];
        const float out = -in + bufOut;
        a.buf[(size_t)a.pos] = in + bufOut * 0.5f;
        if (++a.pos >= (int)a.buf.size()) a.pos = 0;
        return out;
    }

    double sampleRate = 44100.0;
    Rev100Params params;
    std::vector<float> preDelay, delayL, delayR, modDelay;
    std::array<std::array<Comb, 8>, 2> comb;
    std::array<std::array<Allpass, 4>, 2> allpass;
    int prePos = 0, dPosL = 0, dPosR = 0, modPos = 0;
    float lfoPhase = 0.f, env = 0.f, gateGain = 1.f, inputEnv = 0.f;
    float inSm = 0.8f, fbSm = 0.8f, dampSm = 0.4f, dfbSm = 0.35f, wetSm = 0.6f, mixSm = 0.35f;
    bool  smoothInit = false;
};
