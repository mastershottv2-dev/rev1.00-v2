// PluginEditor.h - REV 1.00 - GUI NATYWNE (JUCE) + grafiki PNG
// Bez WebView2/HTML: panel rysowany przez juce::Graphics z assetow PNG (assets/*.png
// pakowane do BinaryData) i tekstu rysowanego natywnie.
#pragma once
#include "PluginProcessor.h"
#include <juce_gui_basics/juce_gui_basics.h>

class REV100AudioProcessorEditor : public juce::AudioProcessorEditor,
                                   private juce::Timer,
                                   private juce::ListBoxModel
{
public:
    explicit REV100AudioProcessorEditor (REV100AudioProcessor&);
    ~REV100AudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp   (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    // ---- ListBoxModel (lista 99 programow) ----
    static constexpr int kListColumns = 4;                       // lista w poziomie
    int getNumRows() override { return (99 + kListColumns - 1) / kListColumns; }
    void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void timerCallback() override;

    // ---- grafiki ----
    struct Look
    {
        juce::Image ring60, ring52, cap46, cap38;
        juce::Image ledOn, ledOff;
        juce::Image btnUp, btnUpDown, btnDown, btnDownDown, btnBlank, btnBlankDown;
        juce::Image powerOn, powerOff;
        juce::Image screenFrame, screenGlass, screenGlare, screenGlow;
        juce::Image legend, band, strip, wordmark, plate;
        juce::Image digit[10], digitDash;
        void load();
    } look;

    // ---- obszary klikalne (we wspolrzednych projektu 1008 x 380) ----
    struct Hit { juce::Rectangle<float> area; juce::String id; };
    std::vector<Hit> hits;
    juce::ListBox list { "programy", nullptr };
    void layoutHits();
    juce::String hitTestDesign (juce::Point<float> p) const;

    // ---- stan interakcji ----
    juce::String dragId, hoverId, pressedId;
    float dragStartValue = 0.0f;
    int   dragStartY = 0;
    bool  listOpen = true;

    // ---- pomocnicze ----
    REV100AudioProcessor& proc;
    float scale() const { return (float) getWidth() / 1008.0f; }
    juce::Point<float> toDesign (juce::Point<int> p) const;
    static float knobAngle (float value);                 // 0..1 -> rad
    juce::String currentPresetName() const;
    juce::String presetName (int number) const;
    void step (int delta);
    void setPreset (int number);
    void savePresetDialog();
    void paintPanel (juce::Graphics&, bool design);
    void paintDock (juce::Graphics&);
    void drawText (juce::Graphics&, const juce::String&, juce::Rectangle<float>,
                   float size, juce::Colour, juce::Justification = juce::Justification::centred,
                   bool bold = false, float tracking = 0.0f);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (REV100AudioProcessorEditor)
};
