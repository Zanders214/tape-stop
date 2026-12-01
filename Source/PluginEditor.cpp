#include "PluginEditor.h"
#include <array>
#include <cmath>

namespace
{
    namespace Draw  = Zanders::Draw;
    namespace Fonts = Zanders::Fonts;

    /** Speed the tape would have at normalised wind-down position u, for the
        given curve: speedShape(u) = (1 - u) ^ (1 + curve * 4). */
    float speedShape (float u, float curve)
    {
        return std::pow (1.0f - juce::jlimit (0.0f, 1.0f, u), 1.0f + curve * 4.0f);
    }

    /** Curve read-out: "LINEAR" / "EXP" / "EXP N.N". */
    juce::String curveLabel (float curve)
    {
        if (curve < 0.12f) return "LINEAR";
        if (curve > 0.88f) return "EXP";
        return "EXP " + juce::String (1.0f + curve * 4.0f, 1);
    }

    /** Time value -> "NNN ms" or "N.NN s" (>= 1000 ms). */
    juce::String formatMs (float ms)
    {
        if (ms >= 1000.0f) return juce::String (ms / 1000.0f, 2) + " s";
        return juce::String (juce::roundToInt (ms)) + " ms";
    }

    /** A signal LED's brightness for how strongly its signal is working
        (Zanders LEDStrip): 0 when off, else 0.2 + 1.6 x intensity, capped at 1. */
    float ledLevel (bool on, float intensity)
    {
        return on ? juce::jmin (1.0f, 0.2f + 1.6f * juce::jlimit (0.0f, 1.0f, intensity)) : 0.0f;
    }

    /** What a key shows: its legend, and the lamp in front of it. */
    struct KeyFace
    {
        juce::String       text;
        juce::Font         font;
        juce::Point<float> lampSize;
        bool               lampOn  = false;
        bool               enabled = true;
    };

    /** A key's legend with its lamp in front, centred on the key. */
    void drawKeyFace (juce::Graphics& g, juce::Rectangle<float> key, const KeyFace& face, const Zanders::Theme& t, float s)
    {
        const float gap  = 6.0f * s;
        const float tw   = Fonts::width (face.font, face.text);
        const float left = key.getCentreX() - (face.lampSize.x + gap + tw) * 0.5f;
        const float cy   = key.getCentreY();

        Draw::keyLamp (g, { left, cy - face.lampSize.y * 0.5f, face.lampSize.x, face.lampSize.y }, face.lampOn, t, s);

        g.setFont (face.font);
        g.setColour (face.enabled ? t.keyLegend : t.keyLegend.withMultipliedAlpha (0.45f));
        g.drawText (face.text, juce::Rectangle (left + face.lampSize.x + gap, key.getY(), tw + 2.0f * s, key.getHeight()),
                    juce::Justification::centredLeft, false);
    }

    /** A meter column's colour by its position: green, then amber, then red; dim when unlit. */
    juce::Colour meterColour (float u, bool on, const Zanders::Theme& t)
    {
        if (u < 0.6f)  return on ? t.meterLow : t.meterLowOff;
        if (u < 0.85f) return on ? t.meterMid : t.meterMidOff;
        return on ? t.meterHigh : t.meterHighOff;
    }
}

// ===========================================================================
// Keys
// ===========================================================================
void StopButton::paintButton (juce::Graphics& g, bool shouldDrawHighlighted, bool shouldDrawDown)
{
    const auto& t = Zanders::theme();
    const auto  b = getLocalBounds().toFloat();
    const float s = b.getHeight() / 28.0f;
    const bool  on = getToggleState();
    const bool  latched = on || shouldDrawDown;   // the key stays in while the tape is stopping

    const auto key = b.reduced (0.5f * s, 0.0f).withTrimmedBottom (2.0f * s);
    Draw::key (g, key, latched, t, s);
    if (shouldDrawHighlighted && ! latched)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (key, 3.0f * s);
    }

    drawKeyFace (g, key, { on ? "STOPPING" : "STOP", Fonts::legend (13.0f * s, false, 0.16f),
                           { 10.0f * s, 3.0f * s }, on, isEnabled() }, t, s);
}

void ReturnToggle::paintButton (juce::Graphics& g, bool shouldDrawHighlighted, bool)
{
    const auto& t = Zanders::theme();
    const auto  b = getLocalBounds().toFloat();
    const float s = b.getHeight() / 20.0f;   // 18 px keys plus room for their shadow
    const bool  snap = getToggleState();      // true == Snap

    const float gap = 8.0f * s;
    const float w   = (b.getWidth() - gap) * 0.5f;
    const std::array<juce::Rectangle<float>, 2> keys {{
        { b.getX(),           b.getY(), w, 18.0f * s },
        { b.getX() + w + gap, b.getY(), w, 18.0f * s }
    }};
    const std::array<const char*, 2> names {{ "SPIN UP", "SNAP" }};

    for (size_t i = 0; i < 2; ++i)
    {
        const bool active = (i == 1) == snap;
        Draw::key (g, keys[i], active, t, s);
        if (shouldDrawHighlighted && ! active)
        {
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.fillRoundedRectangle (keys[i], 3.0f * s);
        }
        drawKeyFace (g, keys[i], { names[i], Fonts::legend (11.0f * s, false, 0.14f),
                                   { 8.0f * s, 3.0f * s }, active, isEnabled() }, t, s);
    }
}

// ===========================================================================
// Editor
// ===========================================================================
TapeStopAudioProcessorEditor::TapeStopAudioProcessorEditor (TapeStopAudioProcessor& p)
    : juce::AudioProcessorEditor (&p), processorRef (p)
{
    // Another Zanders plug-in may have changed the theme since this one last looked.
    Zanders::ThemeManager::get().reloadSavedMode();
    Zanders::ThemeManager::get().addListener (this);
    setLookAndFeel (&lnf);

    auto setupFader = [this] (juce::Slider& sl, const juce::String& tip)
    {
        sl.setSliderStyle (juce::Slider::LinearHorizontal);
        sl.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        sl.setTooltip (tip);
        addAndMakeVisible (sl);
    };

    setupFader (stopTimeSlider,  "Stop time: how long the tape takes to wind down.");
    setupFader (startTimeSlider, "Start time: how long the tape takes to spin back up.");
    setupFader (curveSlider,     "Curve: linear, or exponential (a fast drop and a long linger).");

    addAndMakeVisible (themeSwitch);
    addAndMakeVisible (presetWindow);
    addAndMakeVisible (stopButton);
    addAndMakeVisible (returnToggle);

    stopAttachment      = std::make_unique<APVTS::ButtonAttachment> (processorRef.getApvts(), "stop",       stopButton);
    returnAttachment    = std::make_unique<APVTS::ButtonAttachment> (processorRef.getApvts(), "returnMode", returnToggle);
    stopTimeAttachment  = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "stopTime",   stopTimeSlider);
    startTimeAttachment = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "startTime",  startTimeSlider);
    curveAttachment     = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "curve",      curveSlider);

    setResizable (true, false);
    setResizeLimits ((int) designWidth, (int) designHeight,
                     (int) (designWidth * 2.0f), (int) (designHeight * 2.0f));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) designWidth / (double) designHeight);

    setSize ((int) designWidth, (int) designHeight);

    lastTickMs = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

TapeStopAudioProcessorEditor::~TapeStopAudioProcessorEditor()
{
    stopTimer();
    if (auto* manager = Zanders::ThemeManager::getInstanceWithoutCreating())
        manager->removeListener (this);
    setLookAndFeel (nullptr);
}

void TapeStopAudioProcessorEditor::themeChanged()
{
    sendLookAndFeelChange();
    repaint();
}

void TapeStopAudioProcessorEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    double dt = (now - lastTickMs) / 1000.0;
    lastTickMs = now;
    dt = juce::jlimit (0.0, 0.05, dt);

    presetWindow.refresh();   // a preset may have come in from the host or another editor

    const float speed = juce::jlimit (0.0f, 1.0f, processorRef.getSpeed());
    reelAngleDeg = std::fmod (reelAngleDeg + dt * 320.0 * speed, 360.0);

    // Only the parts that move: the reels, the LEDs, the meter and the
    // fader read-outs (the faders repaint themselves).
    const auto& L = layout;
    const float pad = 4.0f * L.s;
    repaint (L.transport.expanded (pad).getSmallestIntegerContainer());
    repaint (L.strip.expanded (pad, 0.0f).getSmallestIntegerContainer());
    repaint (L.meterLabel.getUnion (L.meter).expanded (pad).getSmallestIntegerContainer());
    repaint (L.faderLabel[0].getUnion (L.faderLabel[2]).getSmallestIntegerContainer());
}

// --- Layout ----------------------------------------------------------------
TapeStopAudioProcessorEditor::Layout
TapeStopAudioProcessorEditor::computeLayout (float widthPx) const
{
    Layout L;
    const float s = widthPx / designWidth;
    L.s = s;
    auto S = [s] (float v) { return v * s; };

    const float x0 = S (26.0f);              // space-26 padding on every side
    const float cw = widthPx - 2.0f * x0;    // 308 at 1x
    float y = S (26.0f);

    // Header (20): wordmark, the preset window filling the gap (18 tall),
    // the theme switch at the right, space-8 apart.
    L.header      = { x0, y, cw, S (20.0f) };
    L.themeSwitch = { x0 + cw - S (41.0f), y + S (2.0f), S (41.0f), S (16.0f) };
    {
        const float wordmarkW = Fonts::width (Fonts::legend (S (17.0f), true, 0.04f), "ZANDERS TapeStop");
        const float left      = x0 + wordmarkW + S (10.0f);
        L.presetWindow = { left, y + S (1.0f), L.themeSwitch.getX() - S (8.0f) - left, S (18.0f) };
    }
    y += S (20.0f) + S (14.0f);

    // Tape-transport window (114).
    L.transport  = { x0, y, cw, S (114.0f) };
    L.reelRadius = S (43.0f);
    L.reel[0]    = { L.transport.getX()     + S (78.0f), L.transport.getCentreY() + S (4.0f) };
    L.reel[1]    = { L.transport.getRight() - S (78.0f), L.transport.getCentreY() + S (4.0f) };
    y += S (114.0f) + S (16.0f);

    // LED strip (40).
    L.strip = { x0, y, cw, S (40.0f) };
    y += S (40.0f) + S (16.0f);

    // STOP key (28, including its shadow).
    L.stopKey = { x0, y, cw, S (28.0f) };
    y += S (28.0f) + S (8.0f);

    // Return row: legend left, two keys right (2 x 70 + space-8).
    {
        const float keysW = S (148.0f);
        L.returnKeys  = { x0 + cw - keysW, y, keysW, S (20.0f) };
        L.returnLabel = { x0, y, cw - keysW - S (8.0f), S (18.0f) };
    }
    y += S (18.0f) + S (20.0f);

    // Slowdown curve as an LED meter: label row, window, axis.
    L.meterLabel = { x0, y, cw, S (14.0f) };
    L.meter      = { x0, y + S (20.0f), cw, S (76.0f) };
    L.meterAxis  = { x0, L.meter.getBottom() + S (4.0f), cw, S (12.0f) };
    y = L.meterAxis.getBottom() + S (20.0f);

    // Engraved divider, then three faders side by side, space-22 apart.
    L.dividerY = y;
    y += S (2.0f) + S (20.0f);
    const float colW = (cw - 2.0f * S (22.0f)) / 3.0f;
    for (size_t i = 0; i < 3; ++i)
    {
        const float x = x0 + (float) i * (colW + S (22.0f));
        L.faderLabel[i] = { x, y, colW, S (14.0f) };
        L.faderTrack[i] = { x, y + S (20.0f), colW, S (20.0f) };
    }

    return L;
}

void TapeStopAudioProcessorEditor::resized()
{
    layout = computeLayout ((float) getWidth());
    lnf.setUiScale (layout.s);

    themeSwitch.setBounds  (layout.themeSwitch.toNearestInt());
    presetWindow.setBounds (layout.presetWindow.toNearestInt());
    stopButton.setBounds   (layout.stopKey.toNearestInt());
    returnToggle.setBounds (layout.returnKeys.toNearestInt());
    stopTimeSlider.setBounds  (layout.faderTrack[0].toNearestInt());
    startTimeSlider.setBounds (layout.faderTrack[1].toNearestInt());
    curveSlider.setBounds     (layout.faderTrack[2].toNearestInt());
}

// --- Paint -----------------------------------------------------------------
void TapeStopAudioProcessorEditor::drawHeader (juce::Graphics& g, const Zanders::Theme& t) const
{
    // Wordmark: ZANDERS in ink-strong, then the plug-in's name in brand-red.
    const auto& L = layout;
    const auto font = Fonts::legend (17.0f * L.s, true, 0.04f);
    g.setFont (font);
    const juce::String house = "ZANDERS ";
    const float houseW = Fonts::width (font, house);
    Draw::engravedText (g, house, L.header, juce::Justification::centredLeft, t.inkStrong, t, L.s);
    Draw::engravedText (g, "TapeStop", L.header.withTrimmedLeft (houseW),
                        juce::Justification::centredLeft, t.brandRed, t, L.s);
}

void TapeStopAudioProcessorEditor::drawReel (juce::Graphics& g, const Zanders::Theme& t,
                                             juce::Point<float> c, float radius, float angleDeg) const
{
    const float s = layout.s;
    const auto full = juce::Rectangle (radius * 2.0f, radius * 2.0f).withCentre (c);

    // The wound tape: dark, with fine concentric rings.
    g.setColour (t.keyBottom);
    g.fillEllipse (full);
    g.setColour (t.keyTop.withAlpha (0.35f));
    const float ringStep = 3.0f * s;
    for (int k = 0;; ++k)
    {
        const float rr = radius - ringStep * (0.5f + (float) k);
        if (rr <= radius * 0.42f)
            break;
        g.drawEllipse (juce::Rectangle (rr * 2.0f, rr * 2.0f).withCentre (c), juce::jmax (0.5f, 0.5f * s));
    }
    g.setColour (t.keyEdge);
    g.drawEllipse (full.reduced (0.5f * s), Draw::hairline (s));

    // The hub: spun metal, like a knob cap, with three teeth that turn with the tape.
    const float hr  = radius * 0.38f;
    const auto  hub = juce::Rectangle (hr * 2.0f, hr * 2.0f).withCentre (c);
    {
        juce::ColourGradient metal (t.capSilverHi, hub.getX() + hr * 0.6f, hub.getY() + hr * 0.5f,
                                    t.capSilverLo, hub.getRight(), hub.getBottom(), true);
        g.setGradientFill (metal);
        g.fillEllipse (hub);
        g.setColour (t.capRim);
        g.drawEllipse (hub.reduced (0.5f * s), Draw::hairline (s));
    }

    juce::Path teeth;
    for (int k = 0; k < 3; ++k)
    {
        juce::Path tooth;
        tooth.addRoundedRectangle (-hr * 0.13f, -hr * 0.86f, hr * 0.26f, hr * 0.42f, hr * 0.06f);
        teeth.addPath (tooth, juce::AffineTransform::rotation (juce::degreesToRadians (angleDeg + 120.0f * (float) k)));
    }
    teeth.applyTransform (juce::AffineTransform::translation (c));
    g.setColour (t.window);
    g.fillPath (teeth);

    // The spindle hole.
    g.fillEllipse (juce::Rectangle (hr * 0.5f, hr * 0.5f).withCentre (c));
}

void TapeStopAudioProcessorEditor::drawTransport (juce::Graphics& g, const Zanders::Theme& t) const
{
    const auto& L = layout;
    const float s = L.s;
    Draw::recess (g, L.transport, 2.0f * s, t.window, t, s);

    // The tape running between the reels, under them.
    {
        const float y = L.reel[0].y + L.reelRadius - 2.0f * s;
        g.setColour (t.keyTop);
        g.fillRect (juce::Rectangle (L.reel[0].x, y, L.reel[1].x - L.reel[0].x, 2.0f * s));
    }

    drawReel (g, t, L.reel[0], L.reelRadius, (float) reelAngleDeg);
    drawReel (g, t, L.reel[1], L.reelRadius, (float) reelAngleDeg);

    // Painted legend inside the window.
    g.setFont (Fonts::legend (10.0f * s, false, 0.08f));
    g.setColour (t.keyLegend);
    g.drawText ("TYPE IV", L.transport.reduced (6.0f * s, 4.0f * s).withHeight (14.0f * s),
                juce::Justification::centredLeft, false);
}

void TapeStopAudioProcessorEditor::drawLedStrip (juce::Graphics& g, const Zanders::Theme& t, float speed) const
{
    const auto& L = layout;
    const float s = L.s;
    const auto& r = L.strip;

    Draw::engravedLineH (g, r.getX(), r.getRight(), r.getY(), t, s);
    Draw::engravedLineH (g, r.getX(), r.getRight(), r.getBottom() - 2.0f * Draw::hairline (s), t, s);

    const bool stopping  = stopButton.getToggleState();
    const bool returning = ! stopping && speed < 0.999f;
    const bool snap      = returnToggle.getToggleState();

    struct Cell { const char* name; juce::Colour colour; float level; juce::String value; };
    const std::array<Cell, 3> cells {{
        { "SPD", t.ledGreen, ledLevel (speed > 0.001f, speed),  juce::String (juce::roundToInt (speed * 100.0f)) + "%" },
        { "BRK", t.ledRed,   ledLevel (stopping, 1.0f),          formatMs ((float) stopTimeSlider.getValue()) },
        { "RET", t.ledBlue,  ledLevel (returning, 1.0f),         snap ? juce::String ("SNAP") : formatMs ((float) startTimeSlider.getValue()) }
    }};

    const float cellW = r.getWidth() / (float) cells.size();
    for (size_t i = 0; i < cells.size(); ++i)
    {
        const auto cell = juce::Rectangle (r.getX() + cellW * (float) i, r.getY(), cellW, r.getHeight());
        if (i > 0)
            Draw::engravedLineV (g, cell.getX(), r.getY() + 2.0f * s, r.getBottom() - 2.0f * s, t, s);

        const float ledX = cell.getX() + 8.0f * s + 5.0f * s;
        Draw::led (g, { ledX, cell.getCentreY() }, 10.0f * s, cells[i].colour, cells[i].level, t, s);

        const float textX = ledX + 5.0f * s + 8.0f * s;
        const auto  text  = juce::Rectangle (textX, cell.getCentreY() - 12.5f * s, cell.getRight() - textX - 4.0f * s, 25.0f * s);
        g.setFont (Fonts::legend (12.0f * s, true, 0.08f));
        Draw::engravedText (g, cells[i].name, text.withHeight (12.0f * s), juce::Justification::centredLeft, t.ink, t, s);
        g.setFont (Fonts::readout (9.0f * s));
        Draw::engravedText (g, cells[i].value, text.withTrimmedTop (13.0f * s), juce::Justification::centredLeft, t.inkMuted, t, s);
    }
}

void TapeStopAudioProcessorEditor::drawMeter (juce::Graphics& g, const Zanders::Theme& t, float curve, float phase) const
{
    const auto& L = layout;
    const float s = L.s;

    g.setFont (Fonts::legend (11.0f * s, true, 0.16f));
    Draw::engravedText (g, "WIND-DOWN", L.meterLabel, juce::Justification::centredLeft, t.ink, t, s);
    g.setFont (Fonts::readout (10.0f * s));
    Draw::engravedText (g, "CURVE " + curveLabel (curve), L.meterLabel, juce::Justification::centredRight, t.inkMuted, t, s);

    Draw::recess (g, L.meter, 4.0f * s, t.meterWindow, t, s, { true, false });

    // 30 columns that follow the slowdown curve, lit up to where the tape is
    // in its wind-down: the lit / unlit boundary is the cursor.
    const auto inner = L.meter.withTrimmedLeft (8.0f * s).withTrimmedRight (8.0f * s)
                              .withTrimmedTop (7.0f * s).withTrimmedBottom (6.0f * s);
    constexpr int N = 30;
    const float gap  = 2.0f * s;
    const float colW = (inner.getWidth() - gap * (float) (N - 1)) / (float) N;
    const float seg  = 3.0f * s;
    const float step = 5.0f * s;

    for (int i = 0; i < N; ++i)
    {
        const float u  = (float) i / (float) (N - 1);
        const bool  on = u <= phase + 1.0e-6f;
        const float h  = inner.getHeight() * (0.06f + 0.94f * speedShape (u, curve));
        const float x  = inner.getX() + (float) i * (colW + gap);

        const auto c = meterColour (u, on, t);

        const auto column = juce::Rectangle (x, inner.getBottom() - h, colW, h);
        if (on)
        {
            g.setColour (c.withAlpha (0.22f));
            g.fillRect (column.expanded (1.0f * s));
        }
        g.setColour (c);
        const auto segments = (int) std::ceil ((h - 0.01f) / step);
        for (int k = 0; k < segments; ++k)
        {
            const float yb  = inner.getBottom() - (float) k * step;
            const float top = juce::jmax (column.getY(), yb - seg);
            g.fillRect (juce::Rectangle (x, top, colW, yb - top));
        }
    }

    drawMeterAxis (g, t);
}

void TapeStopAudioProcessorEditor::drawMeterAxis (juce::Graphics& g, const Zanders::Theme& t) const
{
    // 0 to 100 % of the wind-down: the ends flush with the window, the rest centred.
    const auto& L = layout;
    const float s = L.s;
    g.setFont (Fonts::readout (9.0f * s));
    const std::array<const char*, 5> ticks {{ "0", "25", "50", "75", "100" }};
    const size_t last = ticks.size() - 1;

    for (size_t i = 0; i < ticks.size(); ++i)
    {
        const float cx = L.meterAxis.getX() + L.meterAxis.getWidth() * (float) i / (float) last;
        auto area = juce::Rectangle (cx - 15.0f * s, L.meterAxis.getY(), 30.0f * s, L.meterAxis.getHeight());
        auto just = juce::Justification (juce::Justification::centred);
        if (i == 0)
        {
            area = area.withX (L.meterAxis.getX());
            just = juce::Justification::centredLeft;
        }
        else if (i == last)
        {
            area = area.withRightX (L.meterAxis.getRight());
            just = juce::Justification::centredRight;
        }
        Draw::engravedText (g, ticks[i], area, just, t.inkMuted, t, s);
    }
}

void TapeStopAudioProcessorEditor::drawFaderLabels (juce::Graphics& g, const Zanders::Theme& t) const
{
    const auto& L = layout;
    const float s = L.s;
    const std::array<const char*, 3> names {{ "STOP", "START", "CURVE" }};
    const std::array<juce::String, 3> values {{
        formatMs ((float) stopTimeSlider.getValue()),
        formatMs ((float) startTimeSlider.getValue()),
        juce::String (curveSlider.getValue(), 2)
    }};

    for (size_t i = 0; i < 3; ++i)
    {
        g.setFont (Fonts::legend (11.0f * s, true, 0.16f));
        Draw::engravedText (g, names[i], L.faderLabel[i], juce::Justification::centredLeft, t.ink, t, s);
        g.setFont (Fonts::readout (10.0f * s));
        Draw::engravedText (g, values[i], L.faderLabel[i], juce::Justification::centredRight, t.inkMuted, t, s);
    }
}

void TapeStopAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto& t = Zanders::theme();
    const auto& L = layout;

    // The plate's rounded corners show its edge colour, not the host behind.
    g.fillAll (t.plateEdge);
    plate.draw (g, getLocalBounds(), t, L.s);

    presetWindow.refresh();   // a preset may have come in from the host or another editor

    const float speed = juce::jlimit (0.0f, 1.0f, processorRef.getSpeed());
    const float phase = juce::jlimit (0.0f, 1.0f, processorRef.getPhase());
    const auto  curve = (float) curveSlider.getValue();

    drawHeader (g, t);
    drawTransport (g, t);
    drawLedStrip (g, t, speed);

    g.setFont (Fonts::legend (11.0f * L.s, true, 0.16f));
    Draw::engravedText (g, "RETURN", L.returnLabel, juce::Justification::centredLeft, t.ink, t, L.s);

    drawMeter (g, t, curve, phase);
    Draw::engravedLineH (g, L.strip.getX(), L.strip.getRight(), L.dividerY, t, L.s);
    drawFaderLabels (g, t);
}
