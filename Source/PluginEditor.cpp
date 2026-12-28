// PluginEditor.cpp - REV 1.00 - panel natywny (JUCE) z assetow PNG
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <BinaryData.h>

namespace
{
    constexpr float kDesignW = 1008.0f;   // 44 px symetrii + 6 px zapasu po prawej
    constexpr float kDesignH = 380.0f;
    constexpr float kPanelH  = 162.0f;

    // geometria panelu (px projektu) — ta sama co w mockupie / assetach
    // --- geometria panelu (px projektu) ---
    // wszystkie galki tej samej wielkosci (60 px), wyswietlacz + lista + przyciski
    // przesuniete w lewo, zeby zrobic miejsce na wieksze galki po prawej.
    const juce::Rectangle<float> kInput  {  44.0f,  44.0f, 60.0f, 60.0f };   // srodek ( 74, 74)
    const juce::Rectangle<float> kMix    { 118.0f,  44.0f, 60.0f, 60.0f };   // srodek (148, 74)
    const juce::Rectangle<float> kDelay  { 690.0f,  44.0f, 60.0f, 60.0f };   // srodek (720, 74)
    const juce::Rectangle<float> kDecay  { 768.0f,  44.0f, 60.0f, 60.0f };   // srodek (798, 74)
    const juce::Rectangle<float> kLevel  { 846.0f,  44.0f, 60.0f, 60.0f };   // srodek (876, 74)
    // wyswietlacz + legenda: troche mniejsze i przesuniete w prawo
    constexpr float kDispSc = 0.94f;
    const juce::Rectangle<float> kScreen { 339.0f,  43.0f, 92.0f, 70.0f };
    const juce::Rectangle<float> kGlass  { 344.0f,  48.0f, 82.0f, 60.0f };
    const juce::Rectangle<float> kLegend { 448.0f,  40.0f,132.0f, 81.0f };
    const juce::Rectangle<float> kMark   { 186.0f,  51.0f,140.0f, 22.8f };  // logo REV1.00 + podpis
    const juce::Rectangle<float> kBand   { 292.0f, 133.0f,674.0f, 24.0f };
    const juce::Rectangle<float> kStrip  { 292.0f,  19.0f,674.0f,  4.0f };  // do konca pasa, nad opisami
    const juce::Rectangle<float> kPower  { 930.0f,  56.0f, 28.0f, 28.0f };  // srodek (944, 70)

    const juce::Rectangle<float> kPgmUp  { 588.0f,  53.0f, 26.0f, 20.0f };
    const juce::Rectangle<float> kPgmDn  { 588.0f,  81.0f, 26.0f, 20.0f };
    const juce::Rectangle<float> kStore  { 628.0f,  53.0f, 36.0f, 20.0f };
    const juce::Rectangle<float> kReset  { 628.0f,  81.0f, 36.0f, 20.0f };

    // wspolne linie podpisow: wartosci, podpisy, MIN/MAX — dla wszystkich galk
    // jedna linia wartosci dla wszystkich galk: 0/10, DRY/WET, MIN/MAX
    // — taka sama odleglosc od skali po lewej i po prawej
    constexpr float kValueY   = 103.0f;
    constexpr float kCaptionY = 121.0f;   // INPUT LEVEL, MIX BALANCE (nizej, nad pasem)
    constexpr float kBtnLabelY = 102.0f;  // PROGRAM pod strzalkami
    constexpr float kKnobTop  = 28.0f;    // DELAY / DECAY / LEVEL nad galkami

    // dok (lista programow)
    const juce::Rectangle<float> kDockLista {  26.0f, 176.0f,  96.0f, 30.0f };
    const juce::Rectangle<float> kDockSave  { 130.0f, 176.0f, 110.0f, 30.0f };
    const juce::Rectangle<float> kDockName  { 271.0f, 176.0f, 274.0f, 30.0f };
    const juce::Rectangle<float> kDockArrows{ 560.0f, 176.0f,  64.0f, 30.0f };

    const juce::Colour kInk      (0xffdfe3f2);
    const juce::Colour kInkDim   (0xff9aa1bd);
    const juce::Colour kBoxBg    (0xff14161d);
    const juce::Colour kBoxLine  (0xff3b4763);
    const juce::Colour kAccent   (0xff8b9bf6);
    const juce::Colour kBlue     (0xff2765fa);   // jeden niebieski: ramki, listwa, luki galk
    const juce::Colour kInkSoft  (0xffc3c9e0);   // podpisy galk — przygaszone

    juce::Image img (const char* data, int size)
    {
        return juce::ImageFileFormat::loadFrom (data, (size_t) size);
    }

    const char* paramIdFor (const juce::String& knob)
    {
        if (knob == "input") return "inputLevel";
        if (knob == "mix")   return "mixBalance";
        if (knob == "delay") return "delayParam";
        if (knob == "decay") return "decayParam";
        if (knob == "level") return "levelParam";
        return nullptr;
    }

    void drawRotated (juce::Graphics& g, const juce::Image& image,
                      juce::Rectangle<float> area, float angleRad)
    {
        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (angleRad, area.getCentreX(), area.getCentreY()));
        g.drawImage (image, area);
        g.restoreState();
    }
}

//==============================================================================
void REV100AudioProcessorEditor::Look::load()
{
    ring60      = img (BinaryData::knob_ring_60_png,      BinaryData::knob_ring_60_pngSize);
    ring52      = img (BinaryData::knob_ring_52_png,      BinaryData::knob_ring_52_pngSize);
    cap46       = img (BinaryData::knob_cap_46_png,       BinaryData::knob_cap_46_pngSize);
    cap38       = img (BinaryData::knob_cap_38_png,       BinaryData::knob_cap_38_pngSize);
    ledOn       = img (BinaryData::led_on_png,            BinaryData::led_on_pngSize);
    ledOff      = img (BinaryData::led_off_png,           BinaryData::led_off_pngSize);
    btnUp       = img (BinaryData::btn_up_png,            BinaryData::btn_up_pngSize);
    btnUpDown   = img (BinaryData::btn_up_pressed_png,    BinaryData::btn_up_pressed_pngSize);
    btnDown     = img (BinaryData::btn_down_png,          BinaryData::btn_down_pngSize);
    btnDownDown = img (BinaryData::btn_down_pressed_png,  BinaryData::btn_down_pressed_pngSize);
    btnBlank    = img (BinaryData::btn_blank_png,         BinaryData::btn_blank_pngSize);
    btnBlankDown= img (BinaryData::btn_blank_pressed_png, BinaryData::btn_blank_pressed_pngSize);
    powerOn     = img (BinaryData::power_on_png,          BinaryData::power_on_pngSize);
    powerOff    = img (BinaryData::power_off_png,         BinaryData::power_off_pngSize);
    screenFrame = img (BinaryData::screen_frame_png,      BinaryData::screen_frame_pngSize);
    screenGlass = img (BinaryData::screen_glass_png,      BinaryData::screen_glass_pngSize);
    screenGlare = img (BinaryData::screen_glare_png,      BinaryData::screen_glare_pngSize);
    screenGlow  = img (BinaryData::screen_glow_png,       BinaryData::screen_glow_pngSize);
    legend      = img (BinaryData::legend_png,            BinaryData::legend_pngSize);
    band        = img (BinaryData::band_blue_png,         BinaryData::band_blue_pngSize);
    strip       = img (BinaryData::strip_line_png,        BinaryData::strip_line_pngSize);
    wordmark    = img (BinaryData::wordmark_png,          BinaryData::wordmark_pngSize);
    plate       = img (BinaryData::panel_plate_png,       BinaryData::panel_plate_pngSize);

    digit[0] = img (BinaryData::digit_0_png, BinaryData::digit_0_pngSize);
    digit[1] = img (BinaryData::digit_1_png, BinaryData::digit_1_pngSize);
    digit[2] = img (BinaryData::digit_2_png, BinaryData::digit_2_pngSize);
    digit[3] = img (BinaryData::digit_3_png, BinaryData::digit_3_pngSize);
    digit[4] = img (BinaryData::digit_4_png, BinaryData::digit_4_pngSize);
    digit[5] = img (BinaryData::digit_5_png, BinaryData::digit_5_pngSize);
    digit[6] = img (BinaryData::digit_6_png, BinaryData::digit_6_pngSize);
    digit[7] = img (BinaryData::digit_7_png, BinaryData::digit_7_pngSize);
    digit[8] = img (BinaryData::digit_8_png, BinaryData::digit_8_pngSize);
    digit[9] = img (BinaryData::digit_9_png, BinaryData::digit_9_pngSize);
    digitDash = img (BinaryData::digit_dash_png, BinaryData::digit_dash_pngSize);
}

//==============================================================================
REV100AudioProcessorEditor::REV100AudioProcessorEditor (REV100AudioProcessor& p)
    : AudioProcessorEditor (p), proc (p)
{
    look.load();
    layoutHits();

    addAndMakeVisible (list);
    list.setModel (this);
    list.setRowHeight (19);          // 4 programy w wierszu, 8 wierszy widocznych
    list.setColour (juce::ListBox::backgroundColourId, kBoxBg);
    list.setColour (juce::ListBox::outlineColourId,    kBoxLine);
    list.setOutlineThickness (0);          // ramke rysuje paintDock (wieksza, rowno od gory i dolu)
    list.selectRow ((proc.getCurrentPreset() - 1) / kListColumns);

    setResizable (true, true);
    setResizeLimits (700, 266, 1600, 608);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio (kDesignW / kDesignH);

    setSize (1008, 380);
    startTimerHz (15);
}

void REV100AudioProcessorEditor::resized()
{
    const float s = scale();
    list.setBounds (juce::Rectangle<float> (26.0f, 218.0f, 956.0f, 152.0f)
                        .transformedBy (juce::AffineTransform::scale (s)).toNearestInt());
}

//==============================================================================
void REV100AudioProcessorEditor::layoutHits()
{
    hits.clear();
    auto add = [this] (juce::Rectangle<float> r, const juce::String& id) { hits.push_back ({ r, id }); };

    add (kInput,  "input");
    add (kMix,    "mix");
    add (kDelay,  "delay");
    add (kDecay,  "decay");
    add (kLevel,  "level");
    add (kScreen, "screen");
    add (kBand,   "band");
    add (kPgmUp,  "pgmUp");
    add (kPgmDn,  "pgmDown");
    add (kStore,  "store");
    add (kReset,  "reset");
    add (kPower,  "power");

    add (kDockLista, "lista");
    add (kDockSave,   "save");
    add (kDockArrows.withTrimmedRight (32.0f), "prev");
    add (kDockArrows.withTrimmedLeft (32.0f),  "next");
}

juce::String REV100AudioProcessorEditor::hitTestDesign (juce::Point<float> p) const
{
    for (auto it = hits.rbegin(); it != hits.rend(); ++it)
        if (it->area.expanded (2.0f).contains (p))
            return it->id;
    return {};
}

juce::Point<float> REV100AudioProcessorEditor::toDesign (juce::Point<int> p) const
{
    const float s = juce::jmax (0.0001f, scale());
    return { p.x / s, p.y / s };
}

float REV100AudioProcessorEditor::knobAngle (float value)
{
    return juce::degreesToRadians (-140.0f + juce::jlimit (0.0f, 1.0f, value) * 280.0f);
}

//==============================================================================
void REV100AudioProcessorEditor::drawText (juce::Graphics& g, const juce::String& text,
                                           juce::Rectangle<float> area, float size,
                                           juce::Colour colour, juce::Justification just,
                                           bool bold, float tracking)
{
    auto font = juce::Font (juce::FontOptions (size));
    font.setBold (bold);
    if (tracking != 0.0f)
        font = font.withExtraKerningFactor (tracking);
    g.setFont (font);
    g.setColour (colour);
    g.drawText (text, area, just, false);
}

void REV100AudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff07070a));
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);

    juce::Graphics::ScopedSaveState ss (g);
    g.addTransform (juce::AffineTransform::scale (scale()));

    paintPanel (g, true);
    paintDock (g);
}

void REV100AudioProcessorEditor::paintPanel (juce::Graphics& g, bool)
{
    g.drawImage (look.plate, juce::Rectangle<float> (0.0f, 0.0f, kDesignW, kPanelH));

    g.drawImage (look.strip, kStrip);

    // --- slowo znakowe
    g.drawImage (look.wordmark, kMark);

    // --- wyswietlacz
    const auto glowR = kScreen.withSizeKeepingCentre (170.0f * kDispSc, 146.0f * kDispSc);
    g.setOpacity (0.30f);
    g.drawImage (look.screenGlow, glowR);
    g.setOpacity (1.0f);

    g.drawImage (look.screenFrame, kScreen);
    g.drawImage (look.screenGlass, kGlass);

    const int number = proc.getCurrentPreset();
    const auto digits = juce::String (number).paddedLeft ('0', 2);
    const float digitW = 42.0f * kDispSc, digitH = 60.0f * kDispSc;   // sprite z marginesem poswiaty
    const float coreW = 30.0f * kDispSc, gap = 8.0f * kDispSc;
    const float x0 = kGlass.getX() + (kGlass.getWidth() - (coreW * 2.0f + gap)) * 0.5f - 6.0f * kDispSc;
    const float y0 = kGlass.getY() + (kGlass.getHeight() - 48.0f * kDispSc) * 0.5f - 6.0f * kDispSc;

    for (int i = 0; i < 2; ++i)                       // widmo (zgaszone 8)
    {
        g.setOpacity (0.28f);
        g.drawImage (look.digit[8], { x0 + i * (coreW + gap), y0, digitW, digitH });
    }
    g.setOpacity (1.0f);

    for (int i = 0; i < 2; ++i)                       // wlasciwe cyfry
    {
        const auto ch = digits[i];
        const auto& image = (ch >= '0' && ch <= '9') ? look.digit[ch - '0'] : look.digitDash;
        g.drawImage (image, { x0 + i * (coreW + gap), y0, digitW, digitH });
    }

    g.setOpacity (0.22f);
    g.drawImage (look.screenGlare, kGlass);
    g.setOpacity (1.0f);

    // --- legenda kategorii
    g.drawImage (look.legend, kLegend);

    // --- galki (wszystkie 60 px, kapsel 46 px)
    const float vIn = proc.getKnobValue ("inputLevel");
    const float vMix = proc.getKnobValue ("mixBalance");
    const float vDly = proc.getKnobValue ("delayParam");
    const float vDec = proc.getKnobValue ("decayParam");
    const float vLev = proc.getKnobValue ("levelParam");

    const juce::Colour kArcBlue (0xff2765fa);      // niebieski elementow aktywnych

    auto knob = [&g, this, &kArcBlue] (juce::Rectangle<float> r, float value)
    {
        g.drawImage (look.ring60, r);
        drawRotated (g, look.cap46, r.reduced (7.0f), knobAngle (value));

        // niebieski luk wartosci tuz przy kapslu (-140deg -> wartosc), NAD bitmapa galki
        const auto c = r.getCentre();
        const float radius = r.getWidth() * 0.5f - 6.0f;
        juce::Path arc;
        arc.addCentredArc (c.x, c.y, radius, radius, 0.0f,
                           knobAngle (0.0f), knobAngle (value), true);
        g.setColour (kArcBlue);
        g.strokePath (arc, juce::PathStrokeType (3.0f,
                                                 juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    };

    knob (kInput, vIn);
    knob (kMix,   vMix);
    knob (kDelay, vDly);
    knob (kDecay, vDec);
    knob (kLevel, vLev);

    // diody nad DELAY / DECAY / LEVEL
    const bool running = ! proc.isBypassed();
    for (auto r : { kDelay, kDecay, kLevel })
    {
        // dioda z boku opisu (po lewej stronie napisu), na linii kKnobTop
        const juce::Rectangle<float> led (r.getCentreX() - 32.0f, kKnobTop + 1.0f, 11.0f, 11.0f);
        g.drawImage (running ? look.ledOn : look.ledOff, led);
    }

    // --- napisy pod galkami (kazdy wycentrowany na srodku swojej galki)
    auto centred = [this, &g] (juce::String text, float cx, float y, float w, float size,
                               juce::Colour colour, bool bold = true, float tracking = 0.14f)
    {
        drawText (g, text, { cx - w * 0.5f, y, w, 12.0f }, size, colour,
                  juce::Justification::centred, bold, tracking);
    };

    centred ("0",     kInput.getCentreX() - 17.0f, kValueY, 28.0f, 7.8f, kInkDim, false, 0.0f);
    centred ("10",    kInput.getCentreX() + 17.0f, kValueY, 32.0f, 7.8f, kInkDim, false, 0.0f);
    centred (u8"INPUT LEVEL", kInput.getCentreX(), kCaptionY, 108.0f, 8.6f, kInkSoft, true, 0.08f);

    centred ("DRY",   kMix.getCentreX() - 16.0f, kValueY, 34.0f, 7.8f, kInkDim, false, 0.0f);
    centred ("WET",   kMix.getCentreX() + 18.0f, kValueY, 34.0f, 7.8f, kInkDim, false, 0.0f);
    centred (u8"MIX BALANCE", kMix.getCentreX(), kCaptionY, 108.0f, 8.6f, kInkSoft, true, 0.08f);

    // --- PEAK L / R: miernik z silnika (peakL/peakR, atak natychmiastowy, opadanie ~350 ms)
    //     nad galka MIX, nad prawa galka nie ma juz miejsca (tam jest pas)
    {
        const float cx = kMix.getCentreX();
        centred ("PEAK", cx, 20.0f, 60.0f, 6.8f, kInkDim, true, 0.12f);

        const float lvlL = proc.peakL.load();
        const float lvlR = proc.peakR.load();
        constexpr float onThreshold = 0.006f;          // ~ -44 dBFS

        g.drawImage (lvlL > onThreshold ? look.ledOn : look.ledOff,
                     { cx - 20.0f, 31.0f, 9.0f, 9.0f });
        g.drawImage (lvlR > onThreshold ? look.ledOn : look.ledOff,
                     { cx, 31.0f, 9.0f, 9.0f });

        drawText (g, "L", { cx - 9.0f,  30.0f, 8.0f, 10.0f }, 6.4f, kInkDim, juce::Justification::centred);
        drawText (g, "R", { cx + 11.0f, 30.0f, 8.0f, 10.0f }, 6.4f, kInkDim, juce::Justification::centred);
    }

    // etykiety nad galkami po prawej + MIN/MAX pod nimi
    centred ("DELAY", kDelay.getCentreX(), kKnobTop,    70.0f, 8.8f, kInk, true, 0.10f);
    centred ("DECAY", kDecay.getCentreX(), kKnobTop,    70.0f, 8.8f, kInk, true, 0.10f);
    centred ("LEVEL", kLevel.getCentreX(), kKnobTop,    70.0f, 8.8f, kInk, true, 0.10f);
    for (auto r : { kDelay, kDecay, kLevel })
    {
        drawText (g, "MIN", { r.getX() - 2.0f,     kValueY, 36.0f, 11.0f }, 8.2f, kInkDim,
                  juce::Justification::centredLeft);
        drawText (g, "MAX", { r.getRight() - 34.0f, kValueY, 36.0f, 11.0f }, 8.2f, kInkDim,
                  juce::Justification::centredRight);
    }

    // --- przyciski + podpisy wycentrowane pod kolumnami
    const bool pd = (pressedId.isNotEmpty());
    g.drawImage (pd && pressedId == "pgmUp"   ? look.btnUpDown   : look.btnUp,   kPgmUp);
    g.drawImage (pd && pressedId == "pgmDown" ? look.btnDownDown : look.btnDown, kPgmDn);
    g.drawImage (pd && pressedId == "store"   ? look.btnBlankDown : look.btnBlank, kStore);
    g.drawImage (pd && pressedId == "reset"   ? look.btnBlankDown : look.btnBlank, kReset);

    drawText (g, "STORE", kStore, 7.6f, kInk, juce::Justification::centred, true, 0.10f);
    drawText (g, "RESET", kReset, 7.6f, kInk, juce::Justification::centred, true, 0.10f);

    // PROGRAM — dokladnie pod para strzalek
    centred ("PROGRAM", kPgmUp.getCentreX(), kBtnLabelY, 60.0f, 7.6f, kInk, true, 0.08f);

    // --- POWER (wiekszy przycisk, podpis wycentrowany pod nim)
    const juce::Rectangle<float> kPowerLed (kPower.getCentreX() - 6.0f, kPower.getY() - 14.0f, 12.0f, 12.0f);
    g.drawImage (running ? look.ledOn : look.ledOff, kPowerLed);

    g.drawImage (proc.isBypassed() ? look.powerOff : look.powerOn, kPower);
    centred ("POWER",  kPower.getCentreX(), kPower.getBottom() + 3.0f, 62.0f, 8.0f, kInk, true, 0.12f);
    centred ("BYPASS", kPower.getCentreX(), kPower.getBottom() + 12.5f, 62.0f, 6.6f, kInkDim, false, 0.06f);

    // --- dolny pas
    g.drawImage (look.band, kBand);
    drawText (g, "INT", kBand.withTrimmedLeft (22.0f), 10.2f, juce::Colour (0xffeef1ff),
              juce::Justification::centredLeft, true, 0.12f);
    // trojkat osobno i 1.5 px wyzej — na rowni z literami
    drawText (g, u8"\u25B2", kBand.withTrimmedLeft (45.0f).translated (0.0f, -1.5f), 10.2f,
              juce::Colour (0xffeef1ff), juce::Justification::centredLeft, true, 0.0f);
    drawText (g, u8"PROGRAM SELECT", kBand, 10.2f, juce::Colour (0xffeef1ff),
              juce::Justification::centred, true, 0.22f);
    drawText (g, u8"BYPASS", kBand.withTrimmedRight (26.0f), 10.2f, juce::Colour (0xffeef1ff),
              juce::Justification::centredRight, true, 0.12f);
}

void REV100AudioProcessorEditor::paintDock (juce::Graphics& g)
{
    // tlo doku
    g.setColour (juce::Colour (0xff0b0c10));
    g.fillRoundedRectangle ({ 26.0f, 168.0f, 956.0f, 44.0f }, 6.0f);

    // AA: cienkie ramki i linie rysujemy jako sciezki (drawRect/fillRect sa bez antyaliasingu)
    auto aaStroke = [&g] (juce::Rectangle<float> r, float thickness)
    {
        juce::Path p;
        p.addRectangle (r);
        g.strokePath (p, juce::PathStrokeType (thickness,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::butt));
    };
    auto aaFill = [&g] (juce::Rectangle<float> r)
    {
        juce::Path p;
        p.addRectangle (r);
        g.fillPath (p);
    };

    // ramka listy presetow — wieksza niz obszar wierszy, zeby odstep u gory = odstepowi u dolu
    // kolor jak wczesniej (przygaszony #3b4763), rysowana sciezka = z antyaliasingiem
    g.setColour (kBoxLine);
    aaStroke ({ 26.5f, 214.5f, 955.0f, 159.0f }, 1.0f);

    auto box = [&g] (juce::Rectangle<float> r)
    {
        g.setColour (kBoxBg);
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (kBoxLine);
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
    };

    // LISTA 99 — niebieska ramka, delikatny gradient w pionie
    g.setGradientFill (juce::ColourGradient (
        listOpen ? juce::Colour (0xff26356a) : juce::Colour (0xff1b2340),
        kDockLista.getX(), kDockLista.getY(),
        listOpen ? juce::Colour (0xff141c33) : juce::Colour (0xff10141f),
        kDockLista.getX(), kDockLista.getBottom(), false));
    g.fillRoundedRectangle (kDockLista, 5.0f);
    g.setColour (kBlue);
    g.drawRoundedRectangle (kDockLista, 5.0f, 1.2f);
    drawText (g, u8"LISTA 99", kDockLista, 10.2f, kInk, juce::Justification::centred, true, 0.12f);

    // + SAVE PRESET — zielona ramka, delikatny gradient w pionie
    g.setGradientFill (juce::ColourGradient (
        juce::Colour (0xff22304a), kDockSave.getX(), kDockSave.getY(),
        juce::Colour (0xff121823), kDockSave.getX(), kDockSave.getBottom(), false));
    g.fillRoundedRectangle (kDockSave, 5.0f);
    g.setColour (juce::Colour (0xff6ab66e));
    g.drawRoundedRectangle (kDockSave, 5.0f, 1.2f);
    drawText (g, u8"+ SAVE PRESET", kDockSave, 10.2f, juce::Colour (0xffedf2ee),
              juce::Justification::centred, true, 0.10f);

    box (kDockName);
    drawText (g, juce::String (proc.getCurrentPreset()).paddedLeft ('0', 2),
              kDockName.withTrimmedLeft (14.0f), 13.5f, kInk, juce::Justification::centredLeft, true, 0.14f);
    drawText (g, currentPresetName(), kDockName.withTrimmedLeft (52.0f).withTrimmedRight (10.0f),
              12.5f, juce::Colour (0xffc9cfee), juce::Justification::centredLeft, false, 0.12f);

    box (kDockArrows);
    g.setColour (kBoxLine);
    aaFill ({ kDockArrows.getX() + 31.0f, kDockArrows.getY() + 8.0f, 1.0f, kDockArrows.getHeight() - 16.0f });
    drawText (g, u8"\u25C0", kDockArrows.withWidth (31.0f), 10.2f, kInk, juce::Justification::centred);
    drawText (g, u8"\u25B6", kDockArrows.withTrimmedLeft (32.0f), 10.2f, kInk, juce::Justification::centred);

    if (proc.storeArmed.load())
        drawText (g, u8"Kliknij STORE ponownie, aby zapisa\u0107", { 271.0f, 212.0f, 500.0f, 14.0f },
                  8.0f, kAccent, juce::Justification::centredLeft);
}

//==============================================================================
juce::String REV100AudioProcessorEditor::presetName (int number) const
{
    const auto user = proc.apvts.state.getProperty ("userName" + juce::String (number)).toString();
    if (user.isNotEmpty())
        return user.toUpperCase();
    return juce::String (proc.getEffectivePreset (number).name).toUpperCase();
}

juce::String REV100AudioProcessorEditor::currentPresetName() const
{
    return presetName (proc.getCurrentPreset());
}

void REV100AudioProcessorEditor::setPreset (int number)
{
    while (number > 99) number -= 99;
    while (number < 1)  number += 99;
    proc.setCurrentPreset (number);
    proc.storeArmed.store (false);
    list.selectRow ((number - 1) / kListColumns);
    list.repaint();
    repaint();
}

void REV100AudioProcessorEditor::step (int delta)
{
    setPreset (proc.getCurrentPreset() + delta);
}

//==============================================================================
void REV100AudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.getPosition());
    const auto id = hitTestDesign (p);
    pressedId = id;
    dragId = id;

    if (id == "pgmUp")        step (1);
    else if (id == "pgmDown") step (-1);
    else if (id == "prev")    step (-1);
    else if (id == "next")    step (1);
    else if (id == "power")
    {
        proc.setBypassed (! proc.isBypassed());
        repaint();
    }
    else if (id == "store")
    {
        if (! proc.storeArmed.load())
        {
            proc.storeArmed.store (true);
        }
        else
        {
            proc.savePresetToCurrentSlot();
            proc.storeArmed.store (false);
        }
        repaint();
    }
    else if (id == "reset")
    {
        proc.resetPresetToFactory (proc.getCurrentPreset());
        proc.storeArmed.store (false);
        repaint();
    }
    else if (id == "lista")
    {
        listOpen = ! listOpen;
        list.setVisible (listOpen);
        layoutHits();
        resized();
        repaint();
    }
    else if (id == "save")
    {
        savePresetDialog();
    }
    else if (paramIdFor (id) != nullptr)
    {
        dragStartValue = proc.getKnobValue (paramIdFor (id));
        dragStartY = (int) p.y;
    }
    else if (id == "screen")
    {
        pressedId.clear();
    }
}

void REV100AudioProcessorEditor::mouseDrag (const juce::MouseEvent& e)
{
    const char* paramId = paramIdFor (dragId);
    if (paramId == nullptr)
        return;

    const float dy = (float) (dragStartY - toDesign (e.getPosition()).y);
    const float value = juce::jlimit (0.0f, 1.0f, dragStartValue + dy / 140.0f);

    if (auto* param = proc.apvts.getParameter (paramId))
        param->setValueNotifyingHost (
            proc.apvts.getParameterRange (paramId).convertTo0to1 (value));

    repaint();
}

void REV100AudioProcessorEditor::mouseUp (const juce::MouseEvent&)
{
    dragId.clear();
    pressedId.clear();
    repaint();
}

void REV100AudioProcessorEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto id = hitTestDesign (toDesign (e.getPosition()));
    if (const char* paramId = paramIdFor (id))
    {
        if (auto* param = proc.apvts.getParameter (paramId))
            param->setValueNotifyingHost (param->getDefaultValue());
        repaint();
    }
}

void REV100AudioProcessorEditor::mouseWheelMove (const juce::MouseEvent& e,
                                                 const juce::MouseWheelDetails& wheel)
{
    const auto id = hitTestDesign (toDesign (e.getPosition()));

    if (id == "screen")
    {
        step (wheel.deltaY > 0 ? 1 : -1);
        return;
    }

    if (const char* paramId = paramIdFor (id))
    {
        const float value = juce::jlimit (0.0f, 1.0f,
            proc.getKnobValue (paramId) + (wheel.deltaY > 0 ? 0.02f : -0.02f));
        if (auto* param = proc.apvts.getParameter (paramId))
            param->setValueNotifyingHost (proc.apvts.getParameterRange (paramId).convertTo0to1 (value));
        repaint();
    }
}

//==============================================================================
void REV100AudioProcessorEditor::savePresetDialog()
{
    auto* aw = new juce::AlertWindow (juce::String::fromUTF8 (u8"Zapisz preset"),
                                      juce::String::fromUTF8 (u8"Podaj nazw\u0119 presetu:"),
                                      juce::MessageBoxIconType::NoIcon);
    aw->addTextEditor ("name", currentPresetName().toLowerCase(), juce::String::fromUTF8 (u8"Nazwa"));
    aw->addButton (juce::String::fromUTF8 (u8"Zapisz"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton (juce::String::fromUTF8 (u8"Anuluj"), 0, juce::KeyPress (juce::KeyPress::escapeKey));

    aw->enterModalState (true,
        juce::ModalCallbackFunction::create ([this, aw] (int result)
        {
            if (result == 1)
            {
                const auto name = aw->getTextEditorContents ("name").trim().toUpperCase();
                const int n = proc.getCurrentPreset();

                if (name.isNotEmpty())
                    proc.apvts.state.setProperty ("userName" + juce::String (n), name, nullptr);

                proc.savePresetToCurrentSlot();
                proc.storeArmed.store (false);
                list.repaint();
                repaint();
            }
        }), true);
}

//==============================================================================
void REV100AudioProcessorEditor::paintListBoxItem (int row, juce::Graphics& g,
                                                   int width, int height, bool selected)
{
    // lista w poziomie: jeden wiersz ListBoxa = 4 programy w 4 kolumnach
    const float cellW = (float) width / (float) kListColumns;

    g.fillAll (juce::Colour (0xff0d0f14));

    for (int c = 0; c < kListColumns; ++c)
    {
        const int number = row * kListColumns + c + 1;
        if (number > 99)
            break;

        const juce::Rectangle<float> cell ((float) c * cellW, 0.0f, cellW, (float) height);
        const bool isCurrent = (number == proc.getCurrentPreset());
        const bool isRowSel  = selected && row == list.getSelectedRow();

        if (isCurrent)
        {
            g.setColour (juce::Colour (0xff2a3450));
            g.fillRoundedRectangle (cell.reduced (2.0f, 1.5f), 3.0f);
            g.setColour (kAccent);
            g.fillRoundedRectangle (cell.reduced (2.0f, 1.5f).withWidth (2.5f), 1.2f);
        }
        else if (isRowSel)
        {
            g.setColour (juce::Colour (0xff161a24));
            g.fillRoundedRectangle (cell.reduced (2.0f, 1.5f), 3.0f);
        }

        // cienka linia miedzy kolumnami
        if (c > 0)
        {
            g.setColour (juce::Colour (0xff1b1f2b));
            juce::Path sep;                                   // AA zamiast fillRect
            sep.addRectangle (cell.getX(), 3.0f, 1.0f, (float) height - 6.0f);
            g.fillPath (sep);
        }

        g.setFont (juce::Font (juce::FontOptions (11.0f)).withExtraKerningFactor (0.04f));
        g.setColour (isCurrent ? juce::Colour (0xffeef1ff) : juce::Colour (0xffc2c8de));
        g.drawText (juce::String (number).paddedLeft ('0', 2),
                    cell.withWidth (30.0f).withTrimmedLeft (10.0f),
                    juce::Justification::centredLeft, false);
        g.drawText (presetName (number),
                    cell.withTrimmedLeft (34.0f).withTrimmedRight (12.0f),
                    juce::Justification::centredLeft, false);

        if (proc.isEdited (number))
        {
            g.setColour (kAccent);
            g.fillEllipse (cell.getRight() - 12.0f, (float) height * 0.5f - 2.0f, 4.0f, 4.0f);
        }
    }
}

void REV100AudioProcessorEditor::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    // klik w konkretna kolumne wybiera program z tego wiersza
    const float cellW = (float) juce::jmax (1, list.getVisibleContentWidth()) / (float) kListColumns;
    const int col = juce::jlimit (0, kListColumns - 1, (int) ((float) e.x / juce::jmax (1.0f, cellW)));
    const int number = row * kListColumns + col + 1;

    if (number <= 99)
        setPreset (number);
}

void REV100AudioProcessorEditor::timerCallback()
{
    if (listOpen)
        list.repaint();
    repaint();
}

//==============================================================================
// Fabryka edytora. Definicja MUSI byc w ktoryms pliku .cpp - bez niej linker
// VST3 zglasza: LNK2001 unresolved external symbol
// "REV100AudioProcessor::createEditor(void)" (blad z buildu 08:56).
juce::AudioProcessorEditor* REV100AudioProcessor::createEditor()
{
    return new REV100AudioProcessorEditor (*this);
}
