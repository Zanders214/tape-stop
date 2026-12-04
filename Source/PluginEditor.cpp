#include "PluginEditor.h"
#include <array>
#include <cmath>

namespace
{
    namespace Draw  = Zanders::Draw;
    namespace Fonts = Zanders::Fonts;

    /** How full each reel's pack is, as a share of its flange: [0] the
        supply reel, nearly full, [1] the take-up reel, part-way. */
    constexpr std::array<float, 2> packFill { 0.86f, 0.58f };

    /** Pro Tools won't make a plug-in window narrower than its own header (about
        453 pt), so a narrower editor sits between grey bands. As an AAX the
        editor therefore opens, and stays, at least this wide; everywhere else
        the design size is the least it goes. */
    constexpr float proToolsLeastWidth = 456.0f;

    float leastScale (juce::AudioProcessor::WrapperType wrapper, float designWidth)
    {
        return wrapper == juce::AudioProcessor::wrapperType_AAX ? proToolsLeastWidth / designWidth : 1.0f;
    }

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

    /** A note-value fader's read-out: "1/4", "1/8T", "1 BAR". */
    juce::String noteLabel (double index)
    {
        const auto i = juce::jlimit (0, TempoSync::numNotes - 1, juce::roundToInt (index));
        return juce::String (TempoSync::notes[(size_t) i].name).toUpperCase();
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

void KeyPair::paintButton (juce::Graphics& g, bool shouldDrawHighlighted, bool)
{
    const auto& t = Zanders::theme();
    const auto  b = getLocalBounds().toFloat();
    const float s = b.getHeight() / 20.0f;   // 18 px keys plus room for their shadow
    const bool  on = getToggleState();        // true == the right-hand key

    const float gap = 8.0f * s;
    const float w   = (b.getWidth() - gap) * 0.5f;
    const std::array<juce::Rectangle<float>, 2> keys {{
        { b.getX(),           b.getY(), w, 18.0f * s },
        { b.getX() + w + gap, b.getY(), w, 18.0f * s }
    }};
    for (size_t i = 0; i < 2; ++i)
    {
        const bool active = (i == 1) == on;
        Draw::key (g, keys[i], active, t, s);
        if (shouldDrawHighlighted && ! active)
        {
            g.setColour (juce::Colours::white.withAlpha (0.05f));
            g.fillRoundedRectangle (keys[i], 3.0f * s);
        }
        drawKeyFace (g, keys[i], { legends[i], Fonts::legend (11.0f * s, false, 0.14f),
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
    setupFader (stopNoteSlider,  "Stop time as a note value at the host's tempo: how long the tape takes to wind down.");
    setupFader (startNoteSlider, "Start time as a note value at the host's tempo: how long the tape takes to spin back up.");
    setupFader (curveSlider,     "Curve: linear, or exponential (a fast drop and a long linger).");

    addAndMakeVisible (themeSwitch);
    addAndMakeVisible (presetWindow);
    addAndMakeVisible (stopButton);
    addAndMakeVisible (returnToggle);
    addAndMakeVisible (syncToggle);

    attachments.stop       = std::make_unique<APVTS::ButtonAttachment> (processorRef.getApvts(), "stop",       stopButton);
    attachments.returnMode = std::make_unique<APVTS::ButtonAttachment> (processorRef.getApvts(), "returnMode", returnToggle);
    attachments.sync       = std::make_unique<APVTS::ButtonAttachment> (processorRef.getApvts(), "sync",       syncToggle);
    attachments.stopTime   = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "stopTime",   stopTimeSlider);
    attachments.startTime  = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "startTime",  startTimeSlider);
    attachments.stopNote   = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "stopNote",   stopNoteSlider);
    attachments.startNote  = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "startNote",  startNoteSlider);
    showSyncedFaders (syncToggle.getToggleState());
    // A click swaps the faders at once; a change from a preset or the host
    // is picked up by the timer.
    syncToggle.onClick = [this] { showSyncedFaders (syncToggle.getToggleState()); };
    attachments.curve      = std::make_unique<APVTS::SliderAttachment> (processorRef.getApvts(), "curve",      curveSlider);

    setResizable (true, false);
    const float least = leastScale (p.wrapperType, designWidth);
    const int leastWidth  = juce::roundToInt (designWidth  * least);
    const int leastHeight = juce::roundToInt (designHeight * least);
    setResizeLimits (leastWidth, leastHeight,
                     (int) (designWidth * 2.0f), (int) (designHeight * 2.0f));
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) designWidth / (double) designHeight);

    setSize (leastWidth, leastHeight);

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

void TapeStopAudioProcessorEditor::showSyncedFaders (bool shouldBeSynced)
{
    synced = shouldBeSynced;
    stopTimeSlider.setVisible  (! synced);
    startTimeSlider.setVisible (! synced);
    stopNoteSlider.setVisible  (synced);
    startNoteSlider.setVisible (synced);
    repaint();
}

void TapeStopAudioProcessorEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    double dt = (now - lastTickMs) / 1000.0;
    lastTickMs = now;
    dt = juce::jlimit (0.0, 0.05, dt);

    presetWindow.refresh();   // a preset may have come in from the host or another editor

    // Sync may have changed from the key, a preset or the host's automation.
    if (syncToggle.getToggleState() != synced)
        showSyncedFaders (syncToggle.getToggleState());
    // A click swaps the faders at once; a change from a preset or the host
    // is picked up by the timer.
    syncToggle.onClick = [this] { showSyncedFaders (syncToggle.getToggleState()); };

    const float speed = juce::jlimit (0.0f, 1.0f, processorRef.getSpeed());
    // The tape moves at one speed, so each reel turns at a rate inversely
    // proportional to the radius of its pack: the part-filled take-up reel
    // spins faster than the full supply reel. Both turn anticlockwise (the
    // tape leaves and joins the packs at their undersides, heading right).
    for (size_t i = 0; i < reelAngleDeg.size(); ++i)
        reelAngleDeg[i] = std::fmod (reelAngleDeg[i] - dt * 240.0 * speed * (double) (packFill[0] / packFill[i]), 360.0);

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
    // Two reels near the top, the head block and its guide posts between
    // them at the bottom, the tape running from one to the other.
    L.reelRadius = S (41.0f);
    L.reel[0]    = { L.transport.getX()     + S (66.0f), L.transport.getY() + S (48.0f) };
    L.reel[1]    = { L.transport.getRight() - S (66.0f), L.transport.getY() + S (48.0f) };
    L.tapeY      = L.transport.getY() + S (97.0f);
    L.guideDx    = S (46.0f);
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
        L.returnRow.keys  = { x0 + cw - keysW, y, keysW, S (20.0f) };
        L.returnRow.label = { x0, y, cw - keysW - S (8.0f), S (18.0f) };
    }
    y += S (18.0f) + S (20.0f);

    // Slowdown curve as an LED meter: label row, window, axis.
    L.meterLabel = { x0, y, cw, S (14.0f) };
    L.meter      = { x0, y + S (20.0f), cw, S (76.0f) };
    L.meterAxis  = { x0, L.meter.getBottom() + S (4.0f), cw, S (12.0f) };
    y = L.meterAxis.getBottom() + S (20.0f);

    // Engraved divider, with the Time row on it: its legend at the left, the
    // MS / SYNC keys at the right under the Return keys, the line between.
    // Then three faders side by side, space-22 apart.
    L.dividerY = y;
    {
        const float keysW = S (148.0f);
        L.syncRow.keys  = { x0 + cw - keysW, y - S (9.0f), keysW, S (20.0f) };
        L.syncRow.label = { x0, y - S (9.0f), S (40.0f), S (18.0f) };
    }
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
    returnToggle.setBounds (layout.returnRow.keys.toNearestInt());
    syncToggle.setBounds   (layout.syncRow.keys.toNearestInt());
    stopTimeSlider.setBounds  (layout.faderTrack[0].toNearestInt());
    startTimeSlider.setBounds (layout.faderTrack[1].toNearestInt());
    stopNoteSlider.setBounds  (layout.faderTrack[0].toNearestInt());
    startNoteSlider.setBounds (layout.faderTrack[1].toNearestInt());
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

void TapeStopAudioProcessorEditor::drawTapePath (juce::Graphics& g, const Zanders::Theme& t) const
{
    // From the underside of the supply pack, over the left guide post, across
    // the head, over the right guide post and up to the underside of the
    // take-up pack.
    const auto& L = layout;
    const float s  = L.s;
    const float cx = L.transport.getCentreX();
    const float guideR = 3.5f * s;
    const std::array<juce::Point<float>, 2> guide {{ { cx - L.guideDx, L.tapeY + guideR },
                                                     { cx + L.guideDx, L.tapeY + guideR } }};

    // Where the tape leaves a pack: the lower of the two tangents from the guide post's top.
    auto tangent = [&L] (int reel, juce::Point<float> to)
    {
        const auto  c  = L.reel[(size_t) reel];
        const float r  = L.reelRadius * packFill[(size_t) reel];
        const auto  d  = to - c;
        const float a  = std::atan2 (d.y, d.x);
        const float b  = std::acos (juce::jlimit (-1.0f, 1.0f, r / d.getDistanceFromOrigin()));
        const juce::Point p1 { c.x + r * std::cos (a + b), c.y + r * std::sin (a + b) };
        const juce::Point p2 { c.x + r * std::cos (a - b), c.y + r * std::sin (a - b) };
        return p1.y > p2.y ? p1 : p2;
    };

    const juce::Point overLeft  { guide[0].x, L.tapeY };
    const juce::Point overRight { guide[1].x, L.tapeY };
    juce::Path tape;
    tape.startNewSubPath (tangent (0, overLeft));
    tape.lineTo (overLeft);
    tape.lineTo (overRight);
    tape.lineTo (tangent (1, overRight));
    g.setColour (t.keyTop);
    g.strokePath (tape, juce::PathStrokeType (1.5f * s));

    // The guide posts: small spun-metal rollers under the tape.
    for (const auto& c : guide)
    {
        const auto post = juce::Rectangle (guideR * 2.0f, guideR * 2.0f).withCentre (c);
        g.setGradientFill (juce::ColourGradient (t.capSilverHi, post.getX(), post.getY(),
                                                 t.capSilverLo, post.getRight(), post.getBottom(), false));
        g.fillEllipse (post);
        g.setColour (t.capRim);
        g.drawEllipse (post, Draw::hairline (s) * 0.75f);
    }

    // The head: a metal block with its gap, the tape running across its top.
    const auto head = juce::Rectangle (22.0f * s, 11.0f * s).withCentre ({ cx, L.tapeY + 5.5f * s + 0.75f * s });
    g.setGradientFill (juce::ColourGradient::vertical (t.capSilverHi, head.getY(), t.capSilverLo, head.getBottom()));
    g.fillRoundedRectangle (head, 2.0f * s);
    g.setColour (t.capRim);
    g.drawRoundedRectangle (head, 2.0f * s, Draw::hairline (s) * 0.75f);
    g.setColour (t.window);
    g.fillRect (juce::Rectangle (Draw::hairline (s), 4.0f * s).withCentre ({ cx, head.getY() + 2.0f * s }));
}

void TapeStopAudioProcessorEditor::drawReel (juce::Graphics& g, const Zanders::Theme& t, int reel) const
{
    const auto& L = layout;
    const float s      = L.s;
    const auto  c      = L.reel[(size_t) reel];
    const float radius = L.reelRadius;
    const float angle  = juce::degreesToRadians ((float) reelAngleDeg[(size_t) reel]);
    const auto  turn   = juce::AffineTransform::rotation (angle).translated (c);

    // The wound tape: dark, with fine rings, as full as this reel is.
    const float pack = radius * packFill[(size_t) reel];
    const float barrel = radius * 0.34f;
    g.setColour (t.keyBottom);
    g.fillEllipse (juce::Rectangle (pack * 2.0f, pack * 2.0f).withCentre (c));
    g.setColour (t.keyTop.withAlpha (0.35f));
    for (int ring = 0;; ++ring)
    {
        const float rr = pack - (1.5f + 3.0f * (float) ring) * s;
        if (rr <= barrel)
            break;
        g.drawEllipse (juce::Rectangle (rr * 2.0f, rr * 2.0f).withCentre (c), juce::jmax (0.5f, 0.5f * s));
    }

    // The front flange: smoked plastic with three cut-outs that show the pack
    // (and how full it is), turning with the reel.
    juce::Path flange;
    flange.addEllipse (-radius, -radius, radius * 2.0f, radius * 2.0f);
    flange.setUsingNonZeroWinding (false);
    for (int k = 0; k < 3; ++k)
    {
        const float mid = juce::MathConstants<float>::twoPi * (float) k / 3.0f;
        const float half = juce::degreesToRadians (34.0f);
        juce::Path window;
        window.addCentredArc (0.0f, 0.0f, radius * 0.88f, radius * 0.88f, 0.0f, mid - half, mid + half, true);
        window.addCentredArc (0.0f, 0.0f, radius * 0.46f, radius * 0.46f, 0.0f, mid + half * 0.8f, mid - half * 0.8f, false);
        window.closeSubPath();
        flange.addPath (window);
    }
    flange.applyTransform (turn);
    g.setColour (t.keyTop.withAlpha (0.55f));
    g.fillPath (flange);
    g.setColour (t.keyEdge);
    g.drawEllipse (juce::Rectangle (radius * 2.0f, radius * 2.0f).withCentre (c).reduced (0.5f * s), Draw::hairline (s));

    // The hub: spun metal, like a knob cap, with the spindle's three lugs.
    const float hr  = radius * 0.3f;
    const auto  hub = juce::Rectangle (hr * 2.0f, hr * 2.0f).withCentre (c);
    g.setGradientFill (juce::ColourGradient (t.capSilverHi, hub.getX() + hr * 0.6f, hub.getY() + hr * 0.5f,
                                             t.capSilverLo, hub.getRight(), hub.getBottom(), true));
    g.fillEllipse (hub);
    g.setColour (t.capRim);
    g.drawEllipse (hub.reduced (0.5f * s), Draw::hairline (s));

    juce::Path lugs;
    for (int k = 0; k < 3; ++k)
    {
        juce::Path lug;
        lug.addRoundedRectangle (-hr * 0.13f, -hr * 0.86f, hr * 0.26f, hr * 0.42f, hr * 0.06f);
        lugs.addPath (lug, juce::AffineTransform::rotation (juce::MathConstants<float>::twoPi * (float) k / 3.0f));
    }
    lugs.applyTransform (turn);
    g.setColour (t.window);
    g.fillPath (lugs);
    g.fillEllipse (juce::Rectangle (hr * 0.5f, hr * 0.5f).withCentre (c));   // the spindle hole
}

void TapeStopAudioProcessorEditor::drawTransport (juce::Graphics& g, const Zanders::Theme& t) const
{
    // A reel-to-reel transport seen through a window cut into the plate.
    const auto& L = layout;
    Draw::recess (g, L.transport, 2.0f * L.s, t.window, t, L.s);

    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (L.transport.toNearestInt());
    drawTapePath (g, t);
    drawReel (g, t, 0);
    drawReel (g, t, 1);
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

    // The times in ms: the faders', or with Sync on what the note values
    // come to at the host's tempo (as the processor last worked them out).
    const float stopMs  = synced ? processorRef.getStopTimeMs()  : (float) stopTimeSlider.getValue();
    const float startMs = synced ? processorRef.getStartTimeMs() : (float) startTimeSlider.getValue();

    struct Cell { const char* name; juce::Colour colour; float level; juce::String value; };
    const std::array<Cell, 3> cells {{
        { "SPD", t.ledGreen, ledLevel (speed > 0.001f, speed),  juce::String (juce::roundToInt (speed * 100.0f)) + "%" },
        { "BRK", t.ledRed,   ledLevel (stopping, 1.0f),          formatMs (stopMs) },
        { "RET", t.ledBlue,  ledLevel (returning, 1.0f),         snap ? juce::String ("SNAP") : formatMs (startMs) }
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
        synced ? noteLabel (stopNoteSlider.getValue())  : formatMs ((float) stopTimeSlider.getValue()),
        synced ? noteLabel (startNoteSlider.getValue()) : formatMs ((float) startTimeSlider.getValue()),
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

void TapeStopAudioProcessorEditor::drawSyncRow (juce::Graphics& g, const Zanders::Theme& t) const
{
    // TIME, then the divider's engraved line up to the MS / SYNC keys.
    const auto& L = layout;
    const float s = L.s;
    const auto  font = Fonts::legend (11.0f * s, true, 0.16f);
    g.setFont (font);
    Draw::engravedText (g, "TIME", L.syncRow.label, juce::Justification::centredLeft, t.ink, t, s);

    const float lineFrom = L.syncRow.label.getX() + Fonts::width (font, "TIME") + 8.0f * s;
    const float lineTo   = L.syncRow.keys.getX() - 8.0f * s;
    Draw::engravedLineH (g, lineFrom, lineTo, L.dividerY, t, s);
}

void TapeStopAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto& t = Zanders::theme();
    const auto& L = layout;

    // The plate's rounded corners show its edge colour, not the host behind.
    g.fillAll (t.plateEdge);
    plate.draw (g, getLocalBounds(), t, L.s);

    const float speed = juce::jlimit (0.0f, 1.0f, processorRef.getSpeed());
    const float phase = juce::jlimit (0.0f, 1.0f, processorRef.getPhase());
    const auto  curve = (float) curveSlider.getValue();

    drawHeader (g, t);
    drawTransport (g, t);
    drawLedStrip (g, t, speed);

    g.setFont (Fonts::legend (11.0f * L.s, true, 0.16f));
    Draw::engravedText (g, "RETURN", L.returnRow.label, juce::Justification::centredLeft, t.ink, t, L.s);

    drawMeter (g, t, curve, phase);
    drawSyncRow (g, t);
    drawFaderLabels (g, t);
}
