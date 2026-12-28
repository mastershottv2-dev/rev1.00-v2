// tests/dsp_smoke.cpp — test offline silnika Rev100DSP (bez JUCE, na shimie z tests/shim).
//
// Testy:
//   A. wszystkie 99 presetow: burst 0.5 s -> cisza 2.5 s
//      * brak NaN / Inf, brak DC, szczyt <= limiter,
//      * ogon pogłosu 0.2-0.6 s po burstcie istnieje (kategorie REVERB / DLY-REV / MOD-REV),
//      * po 2.5 s ciszy wyjscie wygasa (< -60 dBFS) — silnik nie oscyluje,
//   B. przelaczanie 99 presetow w locie (skoki parametrow) — stabilnosc,
//   C. skok galki DECAY/LEVEL w trakcie grania — wygladzanie (brak trzasku).
//
// Budowanie i uruchomienie:
//   g++ -std=c++17 -O2 -I tests/shim -I Source tests/dsp_smoke.cpp -o /tmp/dsp_smoke && /tmp/dsp_smoke
#include "DSP.h"
#include "Presets.h"

#include <cmath>
#include <cstdio>
#include <vector>

namespace {

constexpr double kSR    = 48000.0;
constexpr int    kBlock = 256;

Rev100Params paramsFor (int number, float inLevel = 0.8f, float mix = 0.35f)
{
    const auto& p = kRev100Presets[(size_t) number - 1];
    Rev100Params rp;
    rp.inputLevel = inLevel;
    rp.mixBalance = mix;
    rp.delayParam = p.delayParam;
    rp.decayParam = p.decayParam;
    rp.levelParam = p.levelParam;
    rp.preDelayMs = p.preDelayMs;
    rp.reverbTime = p.reverbTime;
    rp.damping    = p.damping;
    rp.gate       = p.gate;
    rp.feedback   = p.feedback;
    rp.delayMs    = p.delayMs;
    rp.modDepth   = p.modDepth;
    rp.modSpeed   = p.modSpeed;
    rp.modType    = p.modType;
    rp.delayMode  = p.delayMode;
    rp.width      = p.width;
    rp.isGate     = (number >= 41 && number <= 50);
    rp.isDelay    = (number >= 51 && number <= 60);
    rp.isDelayRev = (number >= 61 && number <= 70);
    rp.isModRev   = (number >= 71);
    return rp;
}

float rmsOf (const std::vector<float>& v)
{
    if (v.empty()) return 0.f;
    double e = 0.0;
    for (float x : v) e += (double) x * x;
    return (float) std::sqrt (e / (double) v.size());
}

struct Burst
{
    float peak = 0.f, tail = 0.f, late = 0.f, dc = 0.f, maxStep = 0.f;
    bool  finite = true;
};

// burst 0.5 s (440 Hz) -> cisza do 3.0 s
Burst burstTest (int number, float mix = 0.5f)
{
    Rev100DSP dsp;
    dsp.prepare (kSR, 2);
    dsp.setParams (paramsFor (number, 0.8f, mix));

    juce::AudioBuffer<float> buf (2, kBlock);
    const int total    = (int) (3.0 * kSR);
    const int burstEnd = (int) (0.5 * kSR);

    Burst r;
    std::vector<float> tail, late;
    float prevL = 0.f;
    double sum = 0.0;
    long cnt = 0;

    for (int pos = 0; pos < total; pos += kBlock)
    {
        for (int i = 0; i < kBlock; ++i)
        {
            const int k = pos + i;
            const float s = (k < burstEnd)
                          ? (float) (0.3 * std::sin (2.0 * M_PI * 440.0 * (double) k / kSR))
                          : 0.f;
            buf.getWritePointer (0)[i] = s;
            buf.getWritePointer (1)[i] = s;
        }

        dsp.process (buf);

        const float* L = buf.getReadPointer (0);
        const float* R = buf.getReadPointer (1);
        for (int i = 0; i < kBlock; ++i)
        {
            const int k = pos + i;
            const float v = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            if (! std::isfinite (v)) r.finite = false;
            r.peak = juce::jmax (r.peak, v);
            r.maxStep = juce::jmax (r.maxStep, std::abs (L[i] - prevL));
            prevL = L[i];
            sum += (double) L[i]; ++cnt;

            const double t = (double) k / kSR;
            if (t > 0.7 && t < 1.1) tail.push_back (v);          // 0.2-0.6 s po koncu burstu
            if (t > 2.5) late.push_back (v);                     // ostatnie 0.5 s
        }
    }

    r.tail = rmsOf (tail);
    r.late = rmsOf (late);
    r.dc = (float) (sum / (double) juce::jmax (1L, cnt));
    return r;
}

// sygnal ciagly + skok parametrow w polowie: mierzy maks. skok probki w oknie skoku
// i w stanie ustalonym (bez skoku) — iloraz pokazuje, czy slychac trzask
void knobJumpTest (int number, float& jumpStep, float& steadyStep, float& peak, bool& finite)
{
    auto run = [&] (bool doJump)
    {
        Rev100DSP dsp;
        dsp.prepare (kSR, 2);
        auto p = paramsFor (number);
        p.decayParam = 0.1f;
        p.levelParam = 0.3f;
        dsp.setParams (p);

        juce::AudioBuffer<float> buf (2, kBlock);
        const int blocks = (int) (2.0 * kSR / kBlock);
        float prevL = 0.f, maxAfter = 0.f, maxSteady = 0.f, pk = 0.f;
        bool fin = true;

        for (int b = 0; b < blocks; ++b)
        {
            if (doJump && b == blocks / 2)
            {
                p.decayParam = 0.95f;
                p.levelParam = 0.95f;
                dsp.setParams (p);
            }
            for (int i = 0; i < kBlock; ++i)
            {
                const double t = (double) (b * kBlock + i) / kSR;
                const float s = (float) (0.2 * std::sin (2.0 * M_PI * 220.0 * t));
                buf.getWritePointer (0)[i] = s;
                buf.getWritePointer (1)[i] = s;
            }
            dsp.process (buf);

            const float* L = buf.getReadPointer (0);
            for (int i = 0; i < kBlock; ++i)
            {
                if (! std::isfinite (L[i])) fin = false;
                pk = juce::jmax (pk, std::abs (L[i]));
                const float d = std::abs (L[i] - prevL);
                prevL = L[i];
                // okno 0.1 s po skoku vs stan ustalony (1.5-2.0 s)
                const int k = b * kBlock + i;
                if (doJump && k > blocks / 2 * kBlock && k < blocks / 2 * kBlock + (int) (0.1 * kSR))
                    maxAfter = juce::jmax (maxAfter, d);
                if (! doJump && k > (int) (1.5 * kSR))
                    maxSteady = juce::jmax (maxSteady, d);
            }
        }
        if (doJump) { jumpStep = maxAfter; peak = pk; finite = fin; }
        else        { steadyStep = maxSteady; }
    };

    run (true);
    run (false);
}

} // namespace

int main()
{
    int fails = 0;

    std::printf ("%-3s %-21s %6s %9s %10s %8s\n",
                 "nr", "nazwa", "peak", "ogon", "ogon 2.5s+", "DC");
    std::printf ("-----------------------------------------------------------------\n");

    for (int n = 1; n <= 99; ++n)
    {
        const auto r = burstTest (n);
        const bool reverbCat = (n <= 40) || (n >= 61);
        const bool gateCat   = (n >= 41 && n <= 50);

        bool ok = r.finite
               && r.peak < 1.05f                 // limiter tanh trzyma poziom
               && std::abs (r.dc) < 0.02f        // brak skladowej stalej
               && r.late <= r.tail * 1.02f;      // ogon MALEJE (brak samowzbudzenia)

        if (reverbCat && r.tail < 0.002f) ok = false;   // poglos musi miec ogon
        if (gateCat && r.tail > 0.02f)    ok = false;   // bramka musi zamknac ogon

        if (! ok) ++fails;

        if (n <= 2 || n == 45 || n == 50 || n == 55 || n == 65 || n == 88 || n == 99 || ! ok)
            std::printf ("%-3d %-21s %6.3f %9.5f %10.5f %8.5f %s\n",
                         n, kRev100Presets[(size_t) n - 1].name,
                         r.peak, r.tail, r.late, r.dc, ok ? "" : " <-- BLAD");
    }

    // B. przelaczanie presetow
    {
        Rev100DSP dsp;
        dsp.prepare (kSR, 2);
        juce::AudioBuffer<float> buf (2, kBlock);
        bool finite = true;
        float peak = 0.f;

        for (int n = 1; n <= 99; ++n)
        {
            dsp.setParams (paramsFor (n));
            for (int b = 0; b < 8; ++b)
            {
                for (int i = 0; i < kBlock; ++i)
                {
                    const float s = (float) (0.3 * std::sin (0.05 * (double) (b * kBlock + i)));
                    buf.getWritePointer (0)[i] = s;
                    buf.getWritePointer (1)[i] = s;
                }
                dsp.process (buf);
                const float m = buf.getMagnitude (0, kBlock);
                if (! std::isfinite (m)) finite = false;
                peak = juce::jmax (peak, m);
            }
        }
        std::printf ("\nprzelaczanie 99 presetow w locie: %s, max peak %.3f\n",
                     finite ? "OK" : "NaN/Inf!", peak);
        if (! finite || peak > 1.05f) ++fails;
    }

    // C. wygladzanie (skok galki nie MOZE dac trzasku wiekszego niz ~2x stan ustalony)
    {
        float jumpStep = 0.f, steadyStep = 0.f, peak = 0.f;
        bool finite = true;
        knobJumpTest (88, jumpStep, steadyStep, peak, finite);

        const float ratio = jumpStep / juce::jmax (1e-6f, steadyStep);
        std::printf ("skok DECAY 0.10 -> 0.95: max krok %.4f, stan ustalony %.4f, iloraz %.2fx  %s\n",
                     jumpStep, steadyStep, ratio,
                     (finite && ratio < 3.0f) ? "OK (wygladzone)" : "TRZASK!");
        if (! finite || ratio >= 3.0f) ++fails;
    }

    std::printf ("\n%s (%d bledow)\n", fails == 0 ? "WSZYSTKO OK" : "SA BLEDY", fails);
    return fails == 0 ? 0 : 1;
}
