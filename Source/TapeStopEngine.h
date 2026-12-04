#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include "RtSafety.h"
#include <atomic>
#include <vector>
#include <cmath>

/**
    TapeStopEngine

    The DSP heart of the tape-stop effect, deliberately kept free of any host /
    plugin plumbing so it can be unit-tested or reused on its own.

    Model: a variable-rate resampler. Each channel owns a ring buffer that is
    written at a constant rate (one sample in, one sample out). A single, shared
    read pointer advances by the current `speed` every sample:

        speed == 1  -> read keeps pace with write  -> transparent / unity
        speed  < 1  -> read falls behind write     -> slower + pitched down
        speed -> 0  -> read pointer freezes         -> the tape has stopped

    `speed` is driven by a normalized ramp `phase` in [0, 1] so the curve knob is
    meaningful:  speed = (1 - phase) ^ (1 + curve * kCurveExp).
    Engaging Stop ramps phase 0->1 over `stopTime`; releasing ramps it 1->0 over
    `startTime`. The ramp itself is the smoother, so `speed` never jumps -> no
    clicks. A short gain fade in the last few percent guarantees a clean,
    DC-free silence at full stop.

    Returning to live: while slowing/stopped the read pointer lags the write
    pointer; because `speed` is capped at 1, that lag would otherwise be
    permanent (and accumulate across gestures). On release the engine resyncs the
    reader back to the write head so the effect returns to transparent, zero-
    latency passthrough. Two behaviours are selectable via `ReturnMode`:

        Snap   -> rejoin the live signal at once (jump to the write head while
                  output is silent, i.e. fully stopped, and fade the live
                  signal in over a few ms so it doesn't start with a click).
                  If released mid-fade while still audible, a short crossfade
                  to the live signal takes over instead.
        SpinUp -> turntable style: the reader accelerates at the ramped speed,
                  easing into full speed, and then a short equal-power
                  crossfade rejoins the live edge. Out of a full (silent) stop
                  it starts from the live edge, so the spin-up plays what is
                  playing now and the crossfade only has to skip the spin-up's
                  own lag, not the whole time Stop was held. Released while
                  still audibly winding down, it crossfades at once to a
                  second reader at the live edge moving at the same speed, so
                  the same holds without a break in the pitch.

    In both modes the reader never runs faster than unity: over-speed reading
    would replay the buffered audio pitched UP (chipmunk / squeal), which is
    exactly the artifact the crossfade resync exists to avoid.
*/
class TapeStopEngine
{
public:
    /** How the tape rejoins the live signal when Stop is released. */
    enum class ReturnMode { SpinUp, Snap };

    TapeStopEngine() = default;

    /** Allocates all buffers. Must be called (off the audio thread) before
        process(). The longest spin-down and spin-up bound the worst-case read
        lag and thus the ring-buffer size. */
    void prepare (double sampleRate, int numChannels, double maxStopTimeSeconds, double maxStartTimeSeconds)
    {
        sr = sampleRate;

        // A wind-down leaves the reader at most the Stop time behind, and a
        // held stop keeps it there (see keepReaderInRange). Spinning back up
        // adds at most the Start time, so the ring holds both: the spin-up
        // then never runs into the cap, which would drag the reader along at
        // unity and flatten the rising pitch. Rounded up to a power of two
        // for cheap mask-wrapping; a little headroom covers the +1
        // interpolation tap.
        maxHoldLag = (long long) std::ceil (maxStopTimeSeconds * sr);
        maxLag     = maxHoldLag + (long long) std::ceil (maxStartTimeSeconds * sr) + 8;

        long long n = 2;
        while (n < maxLag + 8)
            n <<= 1;
        bufferSize = n;
        mask = bufferSize - 1;

        channels.assign ((size_t) juce::jmax (1, numChannels),
                         std::vector<float> ((size_t) bufferSize, 0.0f));

        resync.inc = 1000.0 / (kResyncFadeMs * sr);
        jump.inc   = resync.inc;
        fadeIn.inc = (float) (1000.0 / (kSnapFadeInMs * sr));

        reset();
    }

    /** As above, with the spin-up as long as the spin-down can be. */
    void prepare (double sampleRate, int numChannels, double maxStopTimeSeconds)
    {
        prepare (sampleRate, numChannels, maxStopTimeSeconds, maxStopTimeSeconds);
    }

    /** Clears history and returns to a transparent, at-rest state. */
    void reset()
    {
        for (auto& ch : channels)
            std::fill (ch.begin(), ch.end(), 0.0f);

        writeIndex = 0;
        readPos    = 0.0;
        phase      = 0.0;
        speed      = 1.0;

        cache.phase = -1.0;         // force advanceRamp to recompute on first use
        cache.curve = -1.0f;
        cache.gain  = 1.0f;

        resync.active = false;
        resync.x      = 0.0;
        resync.updateGains();

        jump.active = false;
        jump.x      = 0.0;
        jump.pos    = 0.0;
        jump.updateGains();

        wasEngaged = false;

        fadeIn.level = 1.0f;

        speedPublished.store (1.0f, std::memory_order_relaxed);
        phasePublished.store (0.0f, std::memory_order_relaxed);
    }

    /** The automatable Stop toggle. Engaging winds the tape down; releasing
        winds it back up. */
    void setStopEngaged (bool shouldStop) noexcept { engaged = shouldStop; }

    /** Spin-down / spin-up durations in milliseconds. A value that isn't a
        finite number is ignored, as for every setting: one NaN reaching the
        read position would silence the output until the next prepare(). */
    void setTimes (float stopTimeMs, float startTimeMs) noexcept
    {
        if (std::isfinite (stopTimeMs))  stopMs  = juce::jmax (1.0f, stopTimeMs);
        if (std::isfinite (startTimeMs)) startMs = juce::jmax (1.0f, startTimeMs);
    }

    /** 0 = linear slowdown, 1 = heavy exponential (fast drop, long linger). */
    void setCurve (float curve01) noexcept
    {
        if (std::isfinite (curve01))
            curve = juce::jlimit (0.0f, 1.0f, curve01);
    }

    /** Selects how the tape rejoins the live signal on release. */
    void setReturnMode (ReturnMode m) noexcept { returnMode = m; }

    /** Live playback rate in [0, 1] (1 = full speed, 0 = stopped). Published
        once per processed block; safe to read from any thread (e.g. the editor's
        UI timer) without locking. */
    float getSpeed() const noexcept { return speedPublished.load (std::memory_order_relaxed); }

    /** Live ramp position in [0, 1] (0 = running, 1 = fully stopped). Published
        once per processed block; thread-safe to read from the UI. */
    float getPhase() const noexcept { return phasePublished.load (std::memory_order_relaxed); }

    /** Processes a block in place. One output sample per input sample.

        Runs on the audio thread, so it must never allocate, lock or syscall.
        TAPESTOP_RT_NONBLOCKING marks it [[clang::nonblocking]] under the RTSan
        build, which enforces exactly that (no-op everywhere else). All buffers
        are allocated up front in prepare(). */
    void process (juce::AudioBuffer<float>& buffer) noexcept TAPESTOP_RT_NONBLOCKING
    {
        const int numCh      = juce::jmin (buffer.getNumChannels(), (int) channels.size());
        const int numSamples = buffer.getNumSamples();

        for (int s = 0; s < numSamples; ++s)
        {
            // 1) Write the incoming sample for every channel at the same index.
            const long long w = writeIndex & mask;
            for (int ch = 0; ch < numCh; ++ch)
                channels[(size_t) ch][(size_t) w] = buffer.getSample (ch, s);

            // Fade to silence over the last few percent of the ramp so a fully
            // stopped tape lands on clean silence rather than a held DC tone.
            // gain is a pure function of speed and is recomputed only when speed
            // changes (in advanceRamp / on Snap), so steady states cost nothing here.
            const float gain = cache.gain;

            // 2) Read each channel at the shared fractional position. A Snap
            //    out of silence fades the live signal in (fadeIn), so it
            //    doesn't start with a step.
            readSample (buffer, numCh, s, w, gain * fadeIn.level);
            if (fadeIn.level < 1.0f)
                fadeIn.level = juce::jmin (1.0f, fadeIn.level + fadeIn.inc);

            // 3) Advance writer (by 1) and reader. While Stop is released the
            //    reader must close the lag it built up so the effect returns to
            //    transparent, zero-latency passthrough (otherwise the latency is
            //    permanent and accumulates across gestures).
            ++writeIndex;

            double readInc = speed;   // curve/ramp-driven base rate, in [0, 1]

            const bool released = wasEngaged && ! engaged; // Stop let go on this sample
            wasEngaged = engaged;

            if (! engaged && ! resync.active)
                startReturn (gain, readInc, released);

            if (resync.active)
                advanceResync (readInc);

            if (jump.active)
                advanceJump();

            readPos += readInc;
            if (jump.active)
                jump.pos += readInc;   // same speed as the tape: never passes the writer
            keepReaderInRange();

            // 4) Advance the control ramp, then map phase -> speed via the curve.
            advanceRamp();
        }

        // Publish the latest control state for the UI (read-only, lock-free).
        speedPublished.store ((float) speed, std::memory_order_relaxed);
        phasePublished.store ((float) phase, std::memory_order_relaxed);
    }

private:
    /** A fractional ring position, ready for linear interpolation. */
    struct Tap
    {
        size_t a0, a1;
        float  frac;

        float read (const std::vector<float>& buf) const noexcept { return buf[a0] + frac * (buf[a1] - buf[a0]); }
    };

    Tap tapAt (double pos) const noexcept
    {
        const auto i0 = (long long) std::floor (pos);
        return { (size_t) (i0 & mask), (size_t) ((i0 + 1) & mask), (float) (pos - (double) i0) };
    }

    /** Writes the output for sample `s`: each channel read at the shared
        fractional position (linear interpolation), scaled by `gain`. */
    void readSample (juce::AudioBuffer<float>& buffer, int numCh, int s, long long w, float gain) const noexcept
    {
        const Tap tape = tapAt (readPos);

        // While jumping, a second reader at the same speed starts from the
        // live edge; it never reads past the sample just written.
        const Tap ahead = tapAt (juce::jmin (jump.pos, (double) writeIndex));

        for (int ch = 0; ch < numCh; ++ch)
        {
            const auto& buf = channels[(size_t) ch];
            float v         = tape.read (buf);

            if (jump.active)
                v = v * jump.fromGain + ahead.read (buf) * jump.toGain;

            float out = v * gain;

            // While resyncing, blend towards the live input (the sample just
            // written at w). The reader keeps advancing at <= unity speed
            // underneath, so nothing is ever replayed pitched up.
            if (resync.active)
                out = out * resync.fromGain + buf[(size_t) w] * resync.toGain;

            buffer.setSample (ch, s, out);
        }
    }

    /** Stop is released and no resync is running: rejoin the live edge.
        `released` is true only on the sample Stop was let go. */
    void startReturn (float gain, double& readInc, bool released) noexcept
    {
        const double gap = (double) writeIndex - readPos; // samples behind live

        if (returnMode == ReturnMode::SpinUp && gain <= kSnapSilenceGain)
        {
            // Spinning up out of a full (silent) stop: start from the live
            // edge. The tape could resume where it stopped, but by now it is
            // the whole hold (up to seconds) behind, and that much audio would
            // have to be skipped when it rejoins live at full speed: an
            // audible jump to different music. From the live edge the spin-up
            // plays what is playing now, and only its own lag (the audio a
            // sub-unity speed falls behind by) is left to close at the end.
            // The output is silent here, so the move is inaudible.
            moveReaderToLiveEdge();
            readInc = 0.0;
        }
        else if (returnMode == ReturnMode::Snap && gain <= kSnapSilenceGain)
        {
            // Fully (or near) stopped: output is silent, so we can jump
            // straight to the live edge and resume at full speed. The live
            // signal fades in over kSnapFadeInMs: starting it at full level
            // mid-waveform would be a step out of silence, i.e. a click. The
            // Start Time ramp is intentionally bypassed here.
            moveReaderToLiveEdge();
            phase   = 0.0;
            speed   = 1.0;
            readInc = 0.0;
            cache.phase = -1.0;   // invalidate cache: advanceRamp re-derives speed
            cache.gain  = 1.0f;   // resumes at unity...
            fadeIn.level = 0.0f;  // ...from silence
        }
        else if (returnMode == ReturnMode::SpinUp && released && ! jump.active && phase > 0.0
                 && gap > kJumpMinGapMs * 0.001 * sr)
        {
            // Spin Up released while the tape is still audibly winding
            // down: it can't be moved silently, and left where it is, the
            // whole lag would be skipped at full speed. Instead, crossfade
            // now from the tape to a second reader at the live edge, both at
            // the same speed, so the pitch carries on unbroken through the
            // fade. The spin-up then plays what is playing now, as it does
            // out of a full stop.
            jump.active     = true;
            jump.x          = 0.0;
            jump.equalPower = true;  // over kJumpMinGapMs apart: different audio
            jump.pos        = (double) writeIndex - readInc; // reads the next sample written
            jump.updateGains();
        }
        else if (gap > 1.0 && ! jump.active && (returnMode == ReturnMode::Snap || phase <= 0.0))
        {
            // Snap-released-while-audible, or SpinUp back at full speed
            // with lag left over: crossfade to the live edge. Reading
            // faster than the writer to catch up would replay the buffer
            // pitched up (the "squeal on quick resume" bug), so the gap
            // is closed by the fade instead of by over-speed reading.
            resync.active = true;
            resync.x      = 0.0;

            // More than a few ms apart, the tape and the live signal are
            // different audio, and a linear crossfade of two unrelated
            // signals dips ~3 dB in the middle (heard as a gap or a bump).
            // Equal-power keeps the level steady. Only when they are nearly
            // the same audio (a tiny lag) does a linear fade sum correctly.
            resync.equalPower = gap > kCorrelatedGapMs * 0.001 * sr;
        }
    }

    /** Moves the resync crossfade on by one sample. */
    void advanceResync (double& readInc) noexcept
    {
        // Re-engaging mid-fade (rapid automation) rewinds the fade back
        // onto the tape reader, so a stop can interrupt a resume without
        // any discontinuity.
        resync.x += engaged ? -resync.inc : resync.inc;
        resync.updateGains();

        if (resync.x >= 1.0)
        {
            // Fully on the live signal: lock the reader to the write head
            // and resume transparent passthrough.
            resync.active = false;
            resync.x      = 0.0;
            moveReaderToLiveEdge();
            readInc       = 0.0;
            phase         = 0.0;
            speed         = 1.0;
            cache.phase   = -1.0;
            cache.gain    = 1.0f;
        }
        else if (resync.x <= 0.0)
        {
            resync.active = false;
            resync.x      = 0.0;
        }
    }

    /** Moves the release jump on by one sample. It runs to the end even if
        Stop is engaged again: both readers move at the same speed, so the
        stop simply carries on from the live-edge reader. Only a move to the
        live edge (moveReaderToLiveEdge) ends it early. */
    void advanceJump() noexcept
    {
        jump.x += jump.inc;
        jump.updateGains();

        if (jump.x >= 1.0)
        {
            readPos     = jump.pos;
            jump.active = false;
            jump.x      = 0.0;
        }
    }

    /** Keeps the reader inside the ring, and locks it to the write head once
        it has caught up. */
    void keepReaderInRange() noexcept
    {
        // While the tape is fully stopped it is silent, so it can be dragged
        // along at no more than the longest spin-down behind: that keeps the
        // Start time's worth of the ring free for the spin-up, however long
        // Stop is held.
        if (phase >= 1.0)
            if (const auto minHoldPos = (double) (writeIndex - maxHoldLag); readPos < minHoldPos)
                readPos = minHoldPos;

        // Never let it fall further behind than maxLag (bounds the buffer).
        // Only a stop re-engaged part-way through a spin-up can get here.
        if (const auto minReadPos = (double) (writeIndex - maxLag); readPos < minReadPos)
            readPos = minReadPos;

        // Once spun back up and caught up, hard-lock to unity so we sit
        // exactly on the write head (no fractional drift, bit-transparent).
        if (! engaged && phase <= 0.0 && (double) writeIndex - readPos <= 1.0)
            moveReaderToLiveEdge();
    }

    /** Puts the reader on the write head. A release jump still fading in is
        dropped: its reader is no nearer live than this, and finishing it
        would move the reader on again, past the writer. Callers do this only
        where the move is inaudible (silent, or already on the live audio). */
    void moveReaderToLiveEdge() noexcept
    {
        readPos     = (double) writeIndex;
        jump.active = false;
        jump.x      = 0.0;
    }

    void advanceRamp() noexcept
    {
        if (const double target = engaged ? 1.0 : 0.0; phase < target)
        {
            const double inc = 1000.0 / (stopMs * sr);   // 0 -> 1 over stopMs
            phase = juce::jmin (target, phase + inc);
        }
        else if (phase > target)
        {
            // 1 -> 0 over startMs, easing into full speed instead of hitting
            // it at the steepest point of the curve (which sounds like the
            // tape suddenly locking to speed). Over the last kLandShare of the
            // ramp, the phase slows as sqrt(phase), so the speed settles onto
            // unity with zero slope. The landing takes twice as long as a
            // straight ramp would; the rest runs (1 + kLandShare) times faster
            // so the whole spin-up still takes startMs.
            const double inc  = (1.0 + kLandShare) * 1000.0 / (startMs * sr);
            const double step = phase < kLandShare ? inc * std::sqrt (phase / kLandShare) : inc;
            phase = juce::jmax (target, phase - step);
        }

        // speed (and the gain derived from it) is a pure function of (phase, curve).
        // Recompute the transcendental only when one of those actually changed —
        // steady running (phase=0) and steady stopped (phase=1) then skip it entirely.
        if (! juce::exactlyEqual (phase, cache.phase) || ! juce::exactlyEqual (curve, cache.curve))
        {
            const double exponent = 1.0 + (double) curve * kCurveExp;
            speed = std::pow (1.0 - phase, exponent);
            cache.phase = phase;
            cache.curve = curve;
            cache.gain  = (speed >= kFadeStart) ? 1.0f : (float) (speed / kFadeStart);
        }
    }

    static constexpr double kCurveExp     = 4.0;     // curve=1 -> exponent 5
    static constexpr double kFadeStart    = 0.05;    // fade to silence below 5% speed
    static constexpr double kResyncFadeMs = 50.0;    // crossfade length when rejoining live
    static constexpr double kCorrelatedGapMs = 1.0;  // below this lag the tape is ~the live audio
    static constexpr double kJumpMinGapMs = 50.0;    // a smaller lag is left for the final crossfade
    static constexpr double kLandShare    = 0.08;    // share of the spin-up ramp that eases into unity
    static constexpr double kSnapFadeInMs = 5.0;     // fade-in when Snap rejoins from silence
    static constexpr float  kSnapSilenceGain = 1.0e-3f; // "silent enough" to jump in Snap mode

    double    sr         = 44100.0;
    long long bufferSize = 0;
    long long mask       = 0;
    long long maxHoldLag = 0;     // furthest behind a held, fully stopped tape is kept
    long long maxLag     = 0;     // furthest behind the reader can ever be

    std::vector<std::vector<float>> channels;

    long long writeIndex = 0;     // monotonic write counter
    double    readPos     = 0.0;  // fractional, shared across channels
    double    phase       = 0.0;  // 0 = running, 1 = fully stopped
    double    speed       = 1.0;  // playback rate (read increment per sample)

    // Cache for the speed/gain curve: recompute std::pow only when (phase, curve)
    // change, so steady running/stopped states pay nothing per sample. Updated
    // wherever speed is written (advanceRamp, the Snap branch, reset).
    struct SpeedCache
    {
        double phase = -1.0;   // phase `speed` was last computed for (-1 = force)
        float  curve = -1.0f;  // curve `speed` was last computed for
        float  gain  = 1.0f;   // gain = f(speed)
    };
    SpeedCache cache;

    // A crossfade from one source (0) to another (1).
    struct Crossfade
    {
        bool   active     = false;
        bool   equalPower = true;  // false: linear, for two sources that are nearly the same audio
        double x          = 0.0;
        double inc        = 1000.0 / (kResyncFadeMs * 44100.0); // per-sample step
        float  fromGain   = 1.0f;  // gains for the current x
        float  toGain     = 0.0f;

        void updateGains() noexcept
        {
            const double t = juce::jlimit (0.0, 1.0, x);

            if (equalPower)
            {
                const double angle = t * juce::MathConstants<double>::halfPi;
                fromGain = (float) std::cos (angle);
                toGain   = (float) std::sin (angle);
            }
            else
            {
                fromGain = (float) (1.0 - t);
                toGain   = (float) t;
            }
        }
    };

    // Resync: blends the (lagging) tape reader into the live input once back
    // at full speed (or on a Snap released while audible), then locks the
    // reader to the write head.
    Crossfade resync;

    // Release jump: on a Spin Up released mid-wind-down, blends the tape into
    // a second reader that starts at the live edge and moves at the same
    // speed, then moves the reader there.
    struct Jump : Crossfade
    {
        double pos = 0.0;   // the second reader's position (never past the writer)
    };
    Jump jump;
    bool wasEngaged = false;   // engaged on the previous sample (release detection)

    // Fade-in of the output after Snap jumps to the live edge from silence.
    struct FadeIn
    {
        float level = 1.0f;                                       // 1 = not fading
        float inc   = (float) (1000.0 / (kSnapFadeInMs * 44100.0)); // per-sample step
    };
    FadeIn fadeIn;

    bool       engaged    = false;
    ReturnMode returnMode = ReturnMode::Snap;
    float      stopMs     = 500.0f;
    float      startMs    = 300.0f;
    float      curve      = 0.5f;

    // UI-facing snapshots of speed/phase, published once per block. Atomic so the
    // editor's message-thread timer can read them while the audio thread writes.
    std::atomic<float> speedPublished { 1.0f };
    std::atomic<float> phasePublished { 0.0f };
};
