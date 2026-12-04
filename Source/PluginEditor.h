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
    Two black keys side by side, the active one latched with its lamp lit, in
    front of a two-way parameter (a bool, or a two-item choice): toggle-off is
    the left key, toggle-on the right one, and a ButtonAttachment maps the
    toggle to the parameter's 0/1 values. Draws at whatever size it is given
    (18 px keys plus room for their shadow at 1x).
*/
class KeyPair : public juce::Button
{
public:
    KeyPair (const juce::String& name, const char* offLegend, const char* onLegend, const juce::String& tip)
        : juce::Button (name), legends {{ offLegend, onLegend }}
    {
        setClickingTogglesState (true);
        juce::Button::setTooltip (tip);
    }

    void paintButton (juce::Graphics&, bool shouldDrawHighlighted, bool shouldDrawDown) override;

private:
    std::array<const char*, 2> legends;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KeyPair)
};

/**
    The Return switch: SPIN UP and SNAP, fronting the `returnMode` choice
    parameter (toggle-on == Snap, choice index 1).
*/
class ReturnToggle : public KeyPair
{
public:
    ReturnToggle()
        : KeyPair ("Return", "SPIN UP", "SNAP",
                   "How the tape comes back: spin up through the buffered audio, or snap straight to live.") {}
};

/**
    The Time switch: MS and SYNC, fronting the `sync` parameter. With SYNC
    latched the Stop and Start faders step through note values.
*/
class SyncToggle : public KeyPair
{
public:
    SyncToggle()
        : KeyPair ("Sync", "MS", "SYNC",
                   "Stop and Start in milliseconds, or in note values at the host's tempo.") {}
};

/**
    Tape Stop in the Zanders rack look (Zanders Plugins Designs): a brushed
    faceplate with the preset window in its header, a reel-to-reel transport
    window whose reels spin and slow with the tape, an LED strip for speed / brake / return, the STOP key, the Return
    keys, the slowdown curve as an LED meter, the Time keys (MS / SYNC) and
    three faders. With SYNC latched the Stop and Start faders are swapped for
    ones that step through note values. Light, dark or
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

    // A row with its legend at the left and a pair of keys at the right.
    struct KeyRow
    {
        juce::Rectangle<float> label;
        juce::Rectangle<float> keys;
    };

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
        KeyRow returnRow;
        juce::Rectangle<float> meterLabel;
        juce::Rectangle<float> meter;
        juce::Rectangle<float> meterAxis;
        float dividerY = 0.0f;
        KeyRow syncRow;                         // on the divider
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
    void drawSyncRow     (juce::Graphics&, const Zanders::Theme&) const;

    /** Shows the note-value faders (Sync on) or the ms ones in their place. */
    void showSyncedFaders (bool synced);

    TapeStopAudioProcessor& processorRef;

    Zanders::LookAndFeel  lnf;
    Zanders::Draw::PlateCache plate;
    juce::TooltipWindow   tooltips { this, 700 };
    Layout                layout;

    Zanders::ThemeSwitch  themeSwitch;
    Zanders::PresetWindow presetWindow { processorRef.getPresets(), designWidth };
    StopButton   stopButton;
    ReturnToggle returnToggle;
    SyncToggle   syncToggle;
    juce::Slider stopTimeSlider;
    juce::Slider startTimeSlider;
    juce::Slider stopNoteSlider;
    juce::Slider startNoteSlider;
    juce::Slider curveSlider;
    bool         synced = false;   // which pair of Stop / Start faders is showing

    // What ties each key and fader to its parameter.
    struct Attachments
    {
        std::unique_ptr<APVTS::ButtonAttachment> stop;
        std::unique_ptr<APVTS::ButtonAttachment> returnMode;
        std::unique_ptr<APVTS::ButtonAttachment> sync;
        std::unique_ptr<APVTS::SliderAttachment> stopTime;
        std::unique_ptr<APVTS::SliderAttachment> startTime;
        std::unique_ptr<APVTS::SliderAttachment> stopNote;
        std::unique_ptr<APVTS::SliderAttachment> startNote;
        std::unique_ptr<APVTS::SliderAttachment> curve;
    };
    Attachments attachments;

    // Animation state.
    std::array<double, 2> reelAngleDeg {};   // [0] supply, [1] take-up
    double lastTickMs   = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TapeStopAudioProcessorEditor)
};
