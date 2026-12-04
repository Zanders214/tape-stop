/*
    Unit tests for TapeStopEngine.

    Headless and framework-free (plain asserts), so they run identically on
    Windows, macOS, and Linux CI without a display. Only juce_audio_basics is
    needed (for juce::AudioBuffer); no GUI / audio-device modules.

    Exit code 0 = all passed, non-zero = failure (picked up by CTest).
*/

#include "TapeStopEngine.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

namespace
{
int failures = 0;

void check (bool condition, const std::string& what)
{
    if (condition)
    {
        std::printf ("  [pass] %s\n", what.c_str());
    }
    else
    {
        std::printf ("  [FAIL] %s\n", what.c_str());
        ++failures;
    }
}

// Fills a single-channel buffer with a sine at the given frequency.
juce::AudioBuffer<float> makeSine (double sampleRate, double freq, int numSamples)
{
    juce::AudioBuffer<float> buf (1, numSamples);
    auto* d = buf.getWritePointer (0);
    for (int i = 0; i < numSamples; ++i)
        d[i] = (float) std::sin (juce::MathConstants<double>::twoPi * freq * i / sampleRate);
    return buf;
}

int countZeroCrossings (const float* d, int start, int len)
{
    int crossings = 0;
    for (int i = start + 1; i < start + len; ++i)
        if ((d[i - 1] <= 0.0f) != (d[i] <= 0.0f))
            ++crossings;
    return crossings;
}

// Pushes a single unit impulse (at sample 0) through the engine and returns the
// output index where it lands -- i.e. the engine's current round-trip latency in
// samples. Returns -1 if the impulse is not found. Assumes the engine is in a
// settled, not-engaged state (so it should be transparent -> delay ~0).
int measureImpulseDelay (TapeStopEngine& engine, int probeLen)
{
    juce::AudioBuffer<float> buf (1, probeLen);
    buf.clear();
    buf.setSample (0, 0, 1.0f);
    engine.process (buf);

    int   peakIdx = -1;
    float peak    = 0.0f;
    for (int i = 0; i < probeLen; ++i)
    {
        const float a = std::abs (buf.getSample (0, i));
        if (a > peak) { peak = a; peakIdx = i; }
    }
    return (peak > 0.5f) ? peakIdx : -1;
}

// Runs `seconds` of a steady tone through the engine, discarding the output.
void runTone (TapeStopEngine& engine, double sr, double seconds, double freq = 220.0)
{
    const int n = (int) (sr * seconds);
    if (n <= 0) return;
    auto buf = makeSine (sr, freq, n);
    engine.process (buf);
}

// ---- Test 1: with Stop never engaged, the effect is bit-transparent. -------
void testUnityPassthrough()
{
    std::printf ("Unity passthrough:\n");
    constexpr double sr = 48000.0;
    const int n = 4096;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setStopEngaged (false);

    auto in  = makeSine (sr, 440.0, n);
    auto buf = in; // copy; processed in place

    engine.process (buf);

    float maxDiff = 0.0f;
    for (int i = 0; i < n; ++i)
        maxDiff = juce::jmax (maxDiff, std::abs (buf.getSample (0, i) - in.getSample (0, i)));

    check (maxDiff < 1.0e-6f, "output equals input when not engaged (maxDiff "
                              + std::to_string (maxDiff) + ")");
}

// ---- Test 2: holding Stop winds down to silence. --------------------------
void testStopReachesSilence()
{
    std::printf ("Stop reaches silence:\n");
    constexpr double sr = 48000.0;
    const float stopMs = 200.0f;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (stopMs, 100.0f);
    engine.setStopEngaged (true);

    // Process well past the spin-down time so the tape is fully stopped.
    const int n = (int) (sr * (stopMs / 1000.0) * 3.0);
    auto buf = makeSine (sr, 440.0, n);
    engine.process (buf);

    // Measure RMS of the final 10% of the block (should be ~silent).
    const int tailStart = n - n / 10;
    double sumSq = 0.0;
    for (int i = tailStart; i < n; ++i)
        sumSq += (double) buf.getSample (0, i) * buf.getSample (0, i);
    const double rms = std::sqrt (sumSq / (n - tailStart));

    check (rms < 1.0e-4, "fully-stopped tail is silent (rms " + std::to_string (rms) + ")");
}

// ---- Test 3: output stays finite and bounded across a stop/start cycle. ----
void testFiniteAndBounded()
{
    std::printf ("Finite and bounded:\n");
    constexpr double sr = 44100.0;

    TapeStopEngine engine;
    engine.prepare (sr, 2, 5.0);
    engine.setTimes (300.0f, 250.0f);

    bool allFinite = true, allBounded = true;

    auto runSeconds = [&] (double seconds)
    {
        const int n = (int) (sr * seconds);
        juce::AudioBuffer<float> buf (2, n);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* d = buf.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
                d[i] = 0.9f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * i / sr);
        }
        engine.process (buf);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float v = buf.getSample (ch, i);
                allFinite  &= std::isfinite (v);
                allBounded &= (std::abs (v) <= 1.5f);
            }
    };

    engine.setStopEngaged (false); runSeconds (0.3); // running
    engine.setStopEngaged (true);  runSeconds (0.6); // wind down + held
    engine.setStopEngaged (false); runSeconds (0.6); // spin back up

    check (allFinite,  "no NaN/Inf anywhere in a stop/start cycle");
    check (allBounded, "output magnitude stays within 1.5");
}

// ---- Test 4: during spin-down the pitch drops (fewer zero crossings). ------
void testPitchDrops()
{
    std::printf ("Pitch drops during spin-down:\n");
    constexpr double sr = 48000.0;
    const float stopMs = 2000.0f; // long ramp so mid-ramp speed is clearly < 1

    const int n = (int) (sr * 1.5); // 1.5 s
    auto buf = makeSine (sr, 1000.0, n);

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (stopMs, 100.0f);
    engine.setCurve (0.5f);

    // First window: still at unity (not engaged yet) -> baseline pitch.
    engine.setStopEngaged (false);
    const int win = 4000;
    juce::AudioBuffer<float> unityBlock (1, win);
    unityBlock.copyFrom (0, 0, buf, 0, 0, win);
    engine.process (unityBlock);
    const int unityCrossings = countZeroCrossings (unityBlock.getReadPointer (0), 0, win);

    // Now engage and process a chunk; sample a window partway into the ramp
    // where speed is well below 1 but signal is still audible.
    engine.setStopEngaged (true);
    juce::AudioBuffer<float> downBlock (1, n);
    downBlock.copyFrom (0, 0, buf, 0, 0, n);
    engine.process (downBlock);

    const int sampleAt = (int) (sr * 0.5); // ~quarter into the 2 s ramp
    const int slowCrossings = countZeroCrossings (downBlock.getReadPointer (0), sampleAt, win);

    check (slowCrossings < unityCrossings,
           "fewer zero crossings while slowing (slow " + std::to_string (slowCrossings)
               + " < unity " + std::to_string (unityCrossings) + ")");
}

// ---- Test 5: Snap mode returns to live (zero latency) after a stop. --------
// Regression for the "notes go silent then replay seconds later" bug: the read
// head used to stay permanently behind the write head after a stop. On current
// (buggy) code this delay would be ~ the hold time; the fix drives it back to 0.
void testReturnsToLiveSnap()
{
    std::printf ("Returns to live (Snap):\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (200.0f, 200.0f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::Snap);

    engine.setStopEngaged (false); runTone (engine, sr, 0.1); // running
    engine.setStopEngaged (true);  runTone (engine, sr, 1.0); // wind down + hold 1 s
    engine.setStopEngaged (false); runTone (engine, sr, 0.3); // released -> snap to live

    const int delay = measureImpulseDelay (engine, (int) (sr * 3.0));
    check (delay >= 0 && delay <= 8,
           "Snap: latency returns to ~0 after a 1 s stop (delay " + std::to_string (delay) + ")");
}

// ---- Test 6: Spin Up mode catches back up to live after a stop. ------------
void testReturnsToLiveSpinUp()
{
    std::printf ("Returns to live (Spin Up):\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (200.0f, 200.0f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

    engine.setStopEngaged (false); runTone (engine, sr, 0.1); // running
    engine.setStopEngaged (true);  runTone (engine, sr, 1.0); // wind down + hold 1 s
    engine.setStopEngaged (false); runTone (engine, sr, 3.0); // released -> spin up + resync

    const int delay = measureImpulseDelay (engine, (int) (sr * 3.0));
    check (delay >= 0 && delay <= 8,
           "Spin Up: latency returns to ~0 after catch-up (delay " + std::to_string (delay) + ")");
}

// ---- Test 7: latency does not accumulate across repeated stop/start cycles. -
void testNoLatencyAccumulation()
{
    std::printf ("No latency accumulation:\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (150.0f, 150.0f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::Snap);

    int worst = 0;
    for (int k = 0; k < 5; ++k)
    {
        engine.setStopEngaged (true);  runTone (engine, sr, 0.5);
        engine.setStopEngaged (false); runTone (engine, sr, 0.3);
        const int delay = measureImpulseDelay (engine, (int) (sr * 2.0));
        worst = juce::jmax (worst, delay);
    }

    check (worst >= 0 && worst <= 8,
           "delay stays ~0 across 5 cycles (worst " + std::to_string (worst) + ")");
}

// ---- Test 8: resuming never pitches the audio up. ---------------------------
// Regression for the "high-pitched squeal on quick resume" bug: the engine used
// to close the read/write gap by reading the ring buffer at up to 2x, which
// replayed the buffered audio an octave up. The output pitch must never exceed
// the input pitch, in either return mode.
void testNoPitchUpOnResume()
{
    std::printf ("No pitch-up on resume:\n");
    constexpr double sr   = 48000.0;
    constexpr double freq = 1000.0;

    auto runCase = [&] (TapeStopEngine::ReturnMode mode, double engagedSeconds,
                        const std::string& what)
    {
        TapeStopEngine engine;
        engine.prepare (sr, 1, 5.0);
        engine.setTimes (200.0f, 200.0f);
        engine.setCurve (0.5f);
        engine.setReturnMode (mode);

        // One phase-continuous sine, processed in three slices so the engine
        // sees running -> stopping -> released without any input discontinuity.
        const int nRun    = (int) (sr * 0.2);
        const int nStop   = (int) (sr * engagedSeconds);
        const int nResume = (int) (sr * 1.0);
        auto full = makeSine (sr, freq, nRun + nStop + nResume);
        float* d  = full.getWritePointer (0);

        auto processSlice = [&] (int start, int len)
        {
            float* ptr = d + start;
            juce::AudioBuffer<float> slice (&ptr, 1, len);
            engine.process (slice);
        };

        engine.setStopEngaged (false); processSlice (0, nRun);
        engine.setStopEngaged (true);  processSlice (nRun, nStop);
        engine.setStopEngaged (false); processSlice (nRun + nStop, nResume);

        // In every short window after release the zero-crossing rate (a pitch
        // proxy) must not exceed the input's. Over-speed catch-up reads at ~2x
        // -> ~2x the crossings.
        const int win = (int) (sr * 0.02); // 20 ms
        const int unityCrossings = (int) (2.0 * freq * win / sr);
        int worst = 0;
        for (int start = nRun + nStop; start + win <= nRun + nStop + nResume; start += win / 2)
            worst = juce::jmax (worst, countZeroCrossings (d, start, win));

        check (worst <= unityCrossings + 4,
               what + ": max crossings per 20 ms window " + std::to_string (worst)
                   + " never exceeds unity " + std::to_string (unityCrossings));
    };

    // Spin Up released from a full stop (the reported repro), and Snap released
    // mid-fade while still audible (the fallback path that used to catch up at 2x).
    runCase (TapeStopEngine::ReturnMode::SpinUp, 1.0,  "SpinUp after full stop");
    runCase (TapeStopEngine::ReturnMode::Snap,   0.06, "Snap released while audible");
}

// ---- Test 9: the UI-facing getSpeed()/getPhase() track the ramp. -----------
// The editor polls these on its timer; they must read back the live state
// (~1/0 while running, ~0/1 once fully stopped) after a processed block.
void testStateGetters()
{
    std::printf ("Speed/phase getters track the ramp:\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (100.0f, 100.0f);

    // At rest: full speed, zero phase.
    engine.setStopEngaged (false);
    runTone (engine, sr, 0.05);
    check (engine.getSpeed() > 0.99f && engine.getPhase() < 0.01f,
           "running -> speed~1, phase~0 (speed " + std::to_string (engine.getSpeed())
               + ", phase " + std::to_string (engine.getPhase()) + ")");

    // Held well past the 100 ms spin-down: stopped.
    engine.setStopEngaged (true);
    runTone (engine, sr, 0.5);
    check (engine.getSpeed() < 0.01f && engine.getPhase() > 0.99f,
           "stopped -> speed~0, phase~1 (speed " + std::to_string (engine.getSpeed())
               + ", phase " + std::to_string (engine.getPhase()) + ")");
}
// ---- Test 10: Spin Up still rises in pitch after a long hold. ---------------
// Regression: the ring only held the Stop time, so once a held stop reached
// that lag the reader was dragged along at unity, and the "spin-up" played at
// full pitch from the start (a fade-in, not a spin-up). Same with the longest
// Stop and Start times and no hold at all.
void testSpinUpAfterLongHold()
{
    std::printf ("Spin Up rises in pitch after a long hold:\n");
    constexpr double sr   = 48000.0;
    constexpr double freq = 1000.0;

    auto runCase = [&] (double heldSeconds, float stopMs, float startMs, float curve, const std::string& what)
    {
        TapeStopEngine engine;
        engine.prepare (sr, 1, 5.0, 5.0);
        engine.setTimes (stopMs, startMs);
        engine.setCurve (curve);
        engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

        const int nRun     = (int) (sr * 0.2);
        const int nHold    = (int) (sr * heldSeconds);
        const int nRelease = (int) (sr * (startMs / 1000.0 + 0.5));
        auto full = makeSine (sr, freq, nRun + nHold + nRelease);
        float* d  = full.getWritePointer (0);
        auto processSlice = [&] (int start, int len)
        {
            float* ptr = d + start;
            juce::AudioBuffer<float> slice (&ptr, 1, len);
            engine.process (slice);
        };
        engine.setStopEngaged (false); processSlice (0, nRun);
        engine.setStopEngaged (true);  processSlice (nRun, nHold);
        engine.setStopEngaged (false); processSlice (nRun + nHold, nRelease);

        // 60 % of the way through the spin-up the tape is still well below
        // full speed ((1 - 0.4)^exponent), so it must sound well below the
        // input's pitch, but not silent. Dragged at unity it would read ~40
        // per 20 ms; muted, 0. By 90 % it must have risen.
        const int win    = (int) (sr * 0.02);
        auto crossingsAt = [&] (double share)
        {
            return countZeroCrossings (d, nRun + nHold + (int) (sr * startMs / 1000.0 * share), win);
        };
        const int slow   = crossingsAt (0.6);
        const int faster = crossingsAt (0.9);
        const int unity  = (int) (2.0 * freq * win / sr);
        check (slow > 0 && slow < unity / 2,
               what + ": crossings 60% into the spin-up " + std::to_string (slow) + " are above 0 and below half of unity "
                   + std::to_string (unity));
        check (faster > slow,
               what + ": and rise by 90% (" + std::to_string (faster) + " > " + std::to_string (slow) + ")");

        const int delay = measureImpulseDelay (engine, (int) (sr * 1.0));
        check (delay >= 0 && delay <= 8, what + ": and it still returns to live (delay " + std::to_string (delay) + ")");
    };

    runCase (6.0, 220.0f,  1000.0f, 0.5f, "held 6 s");
    runCase (8.0, 4000.0f, 2000.0f, 0.3f, "Long Wind-Down held 4 s past its stop");
    runCase (5.0, 5000.0f, 5000.0f, 1.0f, "longest Stop and Start, no hold");
}

// ---- Test 11: Snap out of a full stop fades the live signal in. -------------
// Regression: it used to start the live signal at full level mid-waveform, a
// step out of silence (a click), e.g. 0 -> 0.8 in one sample on a held tone.
void testSnapFadesInFromSilence()
{
    std::printf ("Snap fades in from silence:\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setTimes (200.0f, 300.0f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::Snap);

    // A low tone at 0.8, released on a peak (a quarter cycle past 1 s).
    constexpr double freq = 40.0;
    const int n   = (int) (sr * 1.5);
    const int rel = (int) (sr * 1.0) + (int) (sr / (4.0 * freq));
    juce::AudioBuffer<float> in (1, n);
    for (int i = 0; i < n; ++i)
        in.setSample (0, i, 0.8f * (float) std::sin (juce::MathConstants<double>::twoPi * freq * i / sr));
    auto out = in;
    float* d = out.getWritePointer (0);
    auto processSlice = [&] (int start, int len)
    {
        float* ptr = d + start;
        juce::AudioBuffer<float> slice (&ptr, 1, len);
        engine.process (slice);
    };
    engine.setStopEngaged (true);  processSlice (0, rel);
    engine.setStopEngaged (false); processSlice (rel, n - rel);

    // The tone itself moves at most 0.0042 per sample; a 5 ms fade adds 0.0033.
    float worstStep = 0.0f;
    for (int i = rel - 64; i < rel + (int) (sr * 0.02); ++i)
        worstStep = juce::jmax (worstStep, std::abs (d[i] - d[i - 1]));
    check (worstStep < 0.01f, "no step out of silence (largest " + std::to_string (worstStep) + " per sample)");

    float maxDiff = 0.0f;
    for (int i = rel + (int) (sr * 0.01); i < n; ++i)
        maxDiff = juce::jmax (maxDiff, std::abs (d[i] - in.getSample (0, i)));
    check (maxDiff < 1.0e-6f, "and it is exactly the live signal 10 ms later (maxDiff " + std::to_string (maxDiff) + ")");
}

// ---- Test 12: a setting that isn't a number is ignored. ---------------------
// A NaN Curve used to make the speed NaN once Stop was engaged, and a NaN read
// position never recovers: the output stayed NaN until the next prepare().
void testNonFiniteSettingsIgnored()
{
    std::printf ("Non-finite settings are ignored:\n");
    constexpr double sr = 48000.0;

    // Spin Up, so the Start time is used after a full stop (Snap skips it).
    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);
    engine.setTimes (200.0f, 200.0f);
    engine.setCurve (std::numeric_limits<float>::quiet_NaN());
    engine.setTimes (std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity());

    bool allFinite = true;
    auto run = [&] (bool engaged, double seconds)
    {
        engine.setStopEngaged (engaged);
        auto buf = makeSine (sr, 220.0, (int) (sr * seconds));
        engine.process (buf);
        for (int i = 0; i < buf.getNumSamples(); ++i)
            allFinite = allFinite && std::isfinite (buf.getSample (0, i));
    };

    // Halfway through each 200 ms ramp the phase is ~0.5, so both times
    // survived the invalid update. (A NaN Stop time clamps to 1 ms, and an
    // infinite Start time never ramps: either would read ~1 here.)
    run (false, 0.1);
    run (true,  0.1);
    const float halfwayDown = engine.getPhase();
    run (true,  0.4);
    run (false, 0.1);
    const float halfwayUp = engine.getPhase();
    run (false, 0.5);

    check (std::abs (halfwayDown - 0.5f) < 0.05f && std::abs (halfwayUp - 0.5f) < 0.05f,
           "the Stop and Start times are kept (phase halfway down " + std::to_string (halfwayDown)
               + ", halfway up " + std::to_string (halfwayUp) + ")");
    check (allFinite, "the output stays finite through a stop and start");
    check (measureImpulseDelay (engine, (int) (sr * 0.5)) == 0, "and returns to transparent passthrough");
}
// ---- Test 13: Spin Up out of a full stop plays what is playing now. ---------
// Regression for the glitch at the end of a spin-up: the tape used to resume
// from where it stopped, so by full speed it was the whole hold (seconds)
// behind, and rejoining live skipped all of that in one crossfade, an audible
// jump to different music. Silence before the release and a tone after it
// show which audio the spin-up plays: the held silence (old) or the tone.
void testSpinUpPlaysCurrentAudio()
{
    std::printf ("Spin Up plays the current audio:\n");
    constexpr double sr      = 48000.0;
    constexpr float  startMs = 450.0f;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0, 5.0);
    engine.setTimes (650.0f, startMs);
    engine.setCurve (0.45f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

    juce::AudioBuffer<float> held (1, (int) (sr * 2.0));
    held.clear();
    engine.setStopEngaged (true);
    engine.process (held);

    engine.setStopEngaged (false);
    auto buf = makeSine (sr, 440.0, (int) (sr * startMs / 1000.0));
    engine.process (buf);

    // The second half of the spin-up: the tone, slowed but clearly there.
    const int half = buf.getNumSamples() / 2;
    const float rms = buf.getRMSLevel (0, half, buf.getNumSamples() - half);
    check (rms > 0.1f, "the tone that is playing now is heard rising (rms " + std::to_string (rms) + ")");
}

// ---- Test 13b: ...also when released mid-wind-down. -------------------------
// Released while the tape is still audibly slowing, it can't be moved
// silently; it used to play the old audio all the way up and skip it all at
// full speed. Now it crossfades to the live edge at once, at the same speed.
void testSpinUpMidWindDownPlaysCurrentAudio()
{
    std::printf ("Spin Up released mid-wind-down plays the current audio:\n");
    constexpr double sr      = 48000.0;
    constexpr float  startMs = 2000.0f;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0, 5.0);
    engine.setTimes (4000.0f, startMs);
    engine.setCurve (0.3f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

    // 3 s into a 4 s stop: still audible, ~1.5 s behind.
    juce::AudioBuffer<float> held (1, (int) (sr * 3.0));
    held.clear();
    engine.setStopEngaged (true);
    engine.process (held);

    engine.setStopEngaged (false);
    auto buf = makeSine (sr, 440.0, (int) (sr * 1.5)); // the spin-up takes ~1.5 s from here
    engine.process (buf);

    const int half = buf.getNumSamples() / 2;
    const float rms = buf.getRMSLevel (0, half, buf.getNumSamples() - half);
    check (rms > 0.1f, "the tone that is playing now is heard rising (rms " + std::to_string (rms) + ")");

    // The jump is a crossfade, not a step: the first 100 ms move no faster
    // than a 440 Hz tone at full level (0.058 per sample).
    float worstStep = 0.0f;
    for (int i = 1; i < (int) (sr * 0.1); ++i)
        worstStep = juce::jmax (worstStep, std::abs (buf.getSample (0, i) - buf.getSample (0, i - 1)));
    check (worstStep < 0.06f, "and the jump has no step (largest " + std::to_string (worstStep) + " per sample)");

    runTone (engine, sr, 1.0);
    const int delay = measureImpulseDelay (engine, (int) (sr * 1.0));
    check (delay >= 0 && delay <= 8, "and it returns to live (delay " + std::to_string (delay) + ")");
}

// ---- Test 13c: a stop and release during the release jump. ------------------
// Regression: re-engaging during the jump's 50 ms crossfade and releasing
// again from silence moved the reader to the live edge but left the jump's
// offset pending; when the jump finished it pushed the reader ~2,500 samples
// ahead of the writer, onto stale audio (silence here, on a steady tone).
void testStopAndReleaseDuringJump()
{
    std::printf ("Stop and release during the release jump:\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0, 5.0);
    engine.setTimes (100.0f, 100.0f);
    engine.setCurve (1.0f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

    const int nRun = (int) (sr * 0.2), nHold = (int) (sr * 0.08), nRel = (int) (sr * 0.002);
    const int nReStop = (int) (sr * 0.025), nAfter = (int) (sr * 1.0);
    auto full = makeSine (sr, 440.0, nRun + nHold + nRel + nReStop + nAfter);
    float* d  = full.getWritePointer (0);
    int pos   = 0;
    auto run  = [&] (bool engaged, int len)
    {
        engine.setStopEngaged (engaged);
        float* ptr = d + pos;
        juce::AudioBuffer<float> slice (&ptr, 1, len);
        engine.process (slice);
        pos += len;
    };
    run (false, nRun);
    run (true,  nHold);   // still audibly slowing: releasing starts a jump
    run (false, nRel);
    run (true,  nReStop); // stop again mid-jump, down to silence
    const int released = pos;
    run (false, nAfter);  // release from silence

    // 30-60 ms into the spin-up the tone is clearly audible, rising. Ahead of
    // the writer it read the ring's stale (here: never written) contents.
    const float rms = full.getRMSLevel (0, released + (int) (sr * 0.03), (int) (sr * 0.03));
    check (rms > 0.1f, "the spin-up plays the tone (rms " + std::to_string (rms) + ")");

    // Past the spin-up and the rejoin, it must be exactly the live tone again.
    const auto in = makeSine (sr, 440.0, full.getNumSamples());
    float maxDiff = 0.0f;
    for (int i = full.getNumSamples() - (int) (sr * 0.5); i < full.getNumSamples(); ++i)
        maxDiff = juce::jmax (maxDiff, std::abs (d[i] - in.getSample (0, i)));
    check (maxDiff < 1.0e-4f, "it returns to the live tone (maxDiff " + std::to_string (maxDiff) + ")");
}

// ---- Test 14: the spin-up eases onto full speed. ----------------------------
// The curve used to reach unity at its steepest point, so the tape sounded as
// if it suddenly locked to speed. Over the last 5 ms the speed must barely
// move, while on average it rises 1 / startMs per ms.
void testSpinUpEasesOntoFullSpeed()
{
    std::printf ("Spin Up eases onto full speed:\n");
    constexpr double sr      = 48000.0;
    constexpr float  startMs = 450.0f;
    constexpr int    block   = 48; // 1 ms

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0, 5.0);
    engine.setTimes (650.0f, startMs);
    engine.setCurve (0.45f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

    engine.setStopEngaged (true);
    runTone (engine, sr, 1.0);
    engine.setStopEngaged (false);

    std::vector<float> speeds;
    for (int i = 0; i < (int) startMs + 50; ++i)
    {
        auto buf = makeSine (sr, 220.0, block);
        engine.process (buf);
        speeds.push_back (engine.getSpeed());
    }

    size_t unity = 0;
    while (unity < speeds.size() && speeds[unity] < 1.0f)
        ++unity;

    float worstRise = 0.0f;
    for (size_t i = unity >= 5 ? unity - 5 : 1; i <= unity && i < speeds.size(); ++i)
        worstRise = juce::jmax (worstRise, speeds[i] - speeds[i - 1]);

    const float averageRise = 1.0f / startMs;
    check (unity < speeds.size() && worstRise < 0.5f * averageRise,
           "the last 5 ms rise at most " + std::to_string (worstRise) + " per ms, under half the average "
               + std::to_string (averageRise));
}

// ---- Test 15: rejoining live keeps the level steady. ------------------------
// The tape and the live signal are different audio by then, and a linear
// crossfade of two unrelated signals dips ~3 dB in the middle.
void testRejoinKeepsLevel()
{
    std::printf ("Rejoining live keeps the level:\n");
    constexpr double sr = 48000.0;

    TapeStopEngine engine;
    engine.prepare (sr, 1, 5.0, 5.0);
    engine.setTimes (650.0f, 450.0f);
    engine.setCurve (0.45f);
    engine.setReturnMode (TapeStopEngine::ReturnMode::SpinUp);

    // A rising chirp (100 Hz + 2 kHz per second) at a steady level: by the
    // rejoin the tape lags by ~300 ms, so it plays ~600 Hz below the live
    // signal, two unrelated tones whose levels add as powers.
    const int nHold  = (int) (sr * 1.0);
    const int nSpin  = (int) (sr * 0.45); // to the end of the spin-up
    const int nAfter = (int) (sr * 0.2);  // well past the crossfade
    juce::AudioBuffer<float> full (1, nHold + nSpin + nAfter);
    for (int i = 0; i < full.getNumSamples(); ++i)
    {
        const double t = i / sr;
        full.setSample (0, i, (float) std::sin (juce::MathConstants<double>::twoPi * (100.0 * t + 1000.0 * t * t)));
    }
    float* d = full.getWritePointer (0);
    auto processSlice = [&] (int start, int len)
    {
        float* ptr = d + start;
        juce::AudioBuffer<float> slice (&ptr, 1, len);
        engine.process (slice);
    };
    engine.setStopEngaged (true);  processSlice (0, nHold);
    engine.setStopEngaged (false); processSlice (nHold, nSpin + nAfter);

    const int after  = nHold + nSpin;
    const int win    = (int) (sr * 0.01);
    const float live = full.getRMSLevel (0, full.getNumSamples() - (int) (sr * 0.05), (int) (sr * 0.05));
    float lowest     = live;
    for (int start = after; start + win <= after + (int) (sr * 0.08); start += win / 4)
        lowest = juce::jmin (lowest, full.getRMSLevel (0, start, win));

    check (lowest > 0.85f * live, "the crossfade never dips below 85% of the live level (lowest "
                                      + std::to_string (lowest / live) + ")");
}
} // namespace

int main()
{
    std::printf ("TapeStopEngine unit tests\n=========================\n");

    testUnityPassthrough();
    testStopReachesSilence();
    testFiniteAndBounded();
    testPitchDrops();
    testReturnsToLiveSnap();
    testReturnsToLiveSpinUp();
    testNoLatencyAccumulation();
    testNoPitchUpOnResume();
    testStateGetters();

    testSpinUpAfterLongHold();
    testSnapFadesInFromSilence();
    testNonFiniteSettingsIgnored();
    testSpinUpPlaysCurrentAudio();
    testSpinUpMidWindDownPlaysCurrentAudio();
    testStopAndReleaseDuringJump();
    testSpinUpEasesOntoFullSpeed();
    testRejoinKeepsLevel();

    std::printf ("=========================\n%s\n",
                 failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED");
    return failures == 0 ? 0 : 1;
}
