#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include "PluginProcessor.h"
#include "Zanders/ZandersLookAndFeel.h"
#include "Zanders/ZandersThemeSwitch.h"
#include "Zanders/ZandersPresetWindow.h"

/**
    The STOP key: a full-width black push key that latches down while the tape
    is stopping, with an amber lamp. A real juce::Button so a ButtonAttachment
    keeps it in sync with the automatable `stop` parameter both ways. Draws at
    whatever size it is given (designed 308 x 28 px).
*/
class StopButton : public juce::Button
{
public:
    StopButton() : juce::Button ("Stop")
    {
        setClickingTogglesState (true);
        juce::Button::setTooltip ("Winds the tape down to a stop. Release to bring it back.");
    }

    void paintButton (juce::Graphics&, bool shouldDrawHighlighted, bool shouldDrawDown) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StopButton)
};

/**
    The Return switch: two black keys, SPIN UP and SNAP, the active one
    latched with its lamp lit. It fronts the `returnMode` choice parameter:
    toggle-on == Snap (choice index 1), toggle-off == Spin Up (index 0); a
    ButtonAttachment maps the bool toggle to the parameter's 0/1 values.
*/
class ReturnToggle : public juce::Button
{
public:
    ReturnToggle() : juce::Button ("Return")
    {
        setClickingTogglesState (true);
        juce::Button::setTooltip ("How the tape comes back: spin up through the buffered audio, or snap straight to live.");
    }

    void paintButton (juce::Graphics&, bool shouldDrawHighlighted, bool shouldDrawDown) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ReturnToggle)
};

/**
    Tape Stop in the Zanders rack look (Zanders Plugins Designs): a brushed
    faceplate with the preset window in its header, a reel-to-reel transport
    window whose reels spin and slow with the tape, an LED strip for speed / brake / return, the STOP key, the Return
    keys, the slowdown curve as an LED meter, and three faders. Light, dark or
    Auto, shared with every Zanders plug-in. A 60 Hz timer polls the engine's
    speed / phase and advances the reels.
*/
class TapeStopAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer,
                                     private Zanders::ThemeManager::Listener
{
public:
    explicit TapeStopAudioProcessorEditor (TapeStopAudioProcessor&);
    ~TapeStopAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // The face at 1x. It scales from 1x to 2x as one picture.
    static constexpr float designWidth  = 360.0f;
    static constexpr float designHeight = 540.0f;

private:
    using APVTS = juce::AudioProcessorValueTreeState;

    // Every part's rectangle for one frame, in pixels.
    struct Layout
    {
        float s = 1.0f;
        juce::Rectangle<float> header;
        juce::Rectangle<float> presetWindow;
        juce::Rectangle<float> themeSwitch;
        juce::Rectangle<float> transport;
        std::array<juce::Point<float>, 2> reel; // [0] = supply, [1] = take-up
        float reelRadius = 0.0f;                // the flange's
        float tapeY      = 0.0f;                // where the tape crosses the head
        float guideDx    = 0.0f;                // each guide post from the window's centre
        juce::Rectangle<float> strip;
        juce::Rectangle<float> stopKey;
        juce::Rectangle<float> returnLabel;
        juce::Rectangle<float> returnKeys;
        juce::Rectangle<float> meterLabel;
        juce::Rectangle<float> meter;
        juce::Rectangle<float> meterAxis;
        float dividerY = 0.0f;
        std::array<juce::Rectangle<float>, 3> faderLabel;
        std::array<juce::Rectangle<float>, 3> faderTrack;
    };

    Layout computeLayout (float widthPx) const;

    void timerCallback() override;
    void themeChanged() override;

    // Paint helpers: they only read member state and draw.
    void drawHeader    (juce::Graphics&, const Zanders::Theme&) const;
    void drawTransport (juce::Graphics&, const Zanders::Theme&) const;
    void drawReel      (juce::Graphics&, const Zanders::Theme&, int reel) const;
    void drawTapePath  (juce::Graphics&, const Zanders::Theme&) const;
    void drawLedStrip  (juce::Graphics&, const Zanders::Theme&, float speed) const;
    void drawMeter     (juce::Graphics&, const Zanders::Theme&, float curve, float phase) const;
    void drawMeterAxis (juce::Graphics&, const Zanders::Theme&) const;
    void drawFaderLabels (juce::Graphics&, const Zanders::Theme&) const;

    TapeStopAudioProcessor& processorRef;

    Zanders::LookAndFeel  lnf;
    Zanders::Draw::PlateCache plate;
    juce::TooltipWindow   tooltips { this, 700 };
    Layout                layout;

    Zanders::ThemeSwitch  themeSwitch;
    Zanders::PresetWindow presetWindow { processorRef.getPresets(), designWidth };
    StopButton   stopButton;
    ReturnToggle returnToggle;
    juce::Slider stopTimeSlider;
    juce::Slider startTimeSlider;
    juce::Slider curveSlider;

    std::unique_ptr<APVTS::ButtonAttachment> stopAttachment;
    std::unique_ptr<APVTS::ButtonAttachment> returnAttachment;
    std::unique_ptr<APVTS::SliderAttachment> stopTimeAttachment;
    std::unique_ptr<APVTS::SliderAttachment> startTimeAttachment;
    std::unique_ptr<APVTS::SliderAttachment> curveAttachment;

    // Animation state.
    std::array<double, 2> reelAngleDeg {};   // [0] supply, [1] take-up
    double lastTickMs   = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeStopAudioProcessorEditor)
};
