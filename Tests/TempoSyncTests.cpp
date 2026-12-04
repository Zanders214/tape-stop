/*
    Unit tests for TempoSync: the note values the Stop and Start faders step
    through with SYNC on, and their length in ms at a tempo.

    Plain C++, headless and framework-free like the engine tests. How the
    processor reads the host's tempo (and falls back when there is none) is
    tested on the real processor in PresetTests.cpp.

    Exit code 0 = all passed, non-zero = failure (picked up by CTest).
*/

#include "TempoSync.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <string>

namespace
{
int failures = 0;

void check (bool condition, const std::string& what)
{
    std::printf ("  [%s] %s\n", condition ? "pass" : "FAIL", what.c_str());
    if (! condition)
        ++failures;
}

bool approx (double a, double b, double tolerance = 1.0e-6) { return std::abs (a - b) <= tolerance; }

constexpr double noLimit = 1.0e9;

double ms (const char* note, double bpm, int numerator = 4, int denominator = 4, double maxMs = noLimit)
{
    return TempoSync::noteToMs (TempoSync::indexOf (note), { bpm, numerator, denominator }, maxMs);
}

void testSteps()
{
    std::printf ("The steps:\n");
    check (TempoSync::numNotes == 15, "fifteen steps, from 1/32 to 2 bars");
    check (TempoSync::indexOf ("1/32") == 0 && TempoSync::indexOf ("2 Bars") == TempoSync::numNotes - 1,
           "shortest first, two bars last");
    check (TempoSync::indexOf ("3/4") == -1, "a name that isn't a step isn't found");
    check (TempoSync::notes[(size_t) TempoSync::defaultStopNote].name == std::string ("1/4")
             && TempoSync::notes[(size_t) TempoSync::defaultStartNote].name == std::string ("1/8"),
           "Stop defaults to 1/4 and Start to 1/8 (500 and 250 ms at 120 bpm)");

    bool rising = true;
    for (int i = 1; i < TempoSync::numNotes; ++i)
        rising = rising && TempoSync::noteToMs (i, {}, noLimit) > TempoSync::noteToMs (i - 1, {}, noLimit);
    check (rising, "each step is longer than the one before (in 4/4), so the fader runs short to long");
}

void testNoteToMs()
{
    std::printf ("Note value to ms:\n");
    check (approx (ms ("1/4", 120.0), 500.0), "1/4 at 120 bpm is 500 ms");
    check (approx (ms ("1/4", 90.0), 60000.0 / 90.0), "1/4 at 90 bpm is 666.7 ms");
    check (approx (ms ("1/8", 120.0), 250.0) && approx (ms ("1/16", 120.0), 125.0) && approx (ms ("1/32", 120.0), 62.5),
           "1/8, 1/16 and 1/32 halve it each time");
    check (approx (ms ("1/2", 120.0), 1000.0), "1/2 at 120 bpm is a second");
    check (approx (ms ("1/4D", 120.0), 750.0) && approx (ms ("1/8D", 120.0), 375.0) && approx (ms ("1/16D", 120.0), 187.5)
             && approx (ms ("1/2D", 120.0), 1500.0),
           "a dotted value is half as long again");
    check (approx (ms ("1/4T", 120.0), 1000.0 / 3.0) && approx (ms ("1/8T", 120.0), 500.0 / 3.0)
             && approx (ms ("1/16T", 120.0), 250.0 / 3.0) && approx (ms ("1/2T", 120.0), 2000.0 / 3.0),
           "a triplet value is two thirds as long (three in the time of two)");
    check (approx (ms ("1/8T", 120.0) * 3.0, ms ("1/4", 120.0)) && approx (ms ("1/4T", 120.0) * 3.0, ms ("1/2", 120.0)),
           "three 1/8T fill a beat, three 1/4T a half note");

    check (approx (ms ("1 Bar", 120.0), 2000.0) && approx (ms ("2 Bars", 120.0), 4000.0), "a bar of 4/4 at 120 bpm is 2 s, two are 4 s");
    check (approx (ms ("1 Bar", 120.0, 3, 4), 1500.0), "a bar of 3/4 is three beats");
    check (approx (ms ("1 Bar", 120.0, 6, 8), 1500.0), "a bar of 6/8 is three quarter notes too");
    check (approx (ms ("1 Bar", 120.0, 7, 8), 1750.0) && approx (ms ("2 Bars", 120.0, 5, 4), 5000.0), "and 7/8, 5/4 as they count");
    check (approx (ms ("1/4", 120.0, 6, 8), 500.0), "a note value doesn't depend on the time signature");
    check (approx (ms ("1 Bar", 120.0, 0, 4), 2000.0) && approx (ms ("1 Bar", 120.0, 3, 0), 2000.0)
             && approx (ms ("1 Bar", 120.0, -3, 4), 2000.0),
           "a time signature that makes no sense counts as 4/4");
}

void testFallbackTempo()
{
    std::printf ("No tempo:\n");
    check (TempoSync::fallbackBpm == 120.0, "the fallback is 120 bpm");
    check (approx (TempoSync::noteToMs (TempoSync::indexOf ("1/4"), {}, noLimit), 500.0),
           "a tempo nobody set is 120 bpm, 4/4");
    check (approx (ms ("1/4", 0.0), 500.0), "0 bpm counts as 120");
    check (approx (ms ("1/4", -90.0), 500.0), "a negative tempo counts as 120");
    check (approx (ms ("1/4", std::numeric_limits<double>::quiet_NaN()), 500.0), "NaN counts as 120");
    check (approx (ms ("1/4", std::numeric_limits<double>::infinity()), 500.0), "infinity counts as 120");
}

void testLimit()
{
    std::printf ("The 5 s limit:\n");
    constexpr double limit = 5000.0;
    check (approx (ms ("2 Bars", 60.0, 4, 4, limit), 5000.0), "two bars of 4/4 at 60 bpm (8 s) are held to 5 s");
    check (approx (ms ("1 Bar", 60.0, 4, 4, limit), 4000.0), "one bar at 60 bpm (4 s) fits");
    check (approx (ms ("2 Bars", 96.0, 4, 4, limit), 5000.0) && approx (ms ("2 Bars", 97.0, 4, 4, limit), 8.0 * 60000.0 / 97.0),
           "two bars fit from 96 bpm up");
    check (approx (ms ("1 Bar", 40.0, 4, 4, limit), 5000.0), "one bar fits down to 48 bpm, and is held below that");
    check (approx (ms ("1/32", 1.0e6, 4, 4, limit), 1.0), "however fast the tempo, a time is at least 1 ms (the ms fader's least)");
    check (approx (TempoSync::noteToMs (-3, {}, limit), 62.5) && approx (TempoSync::noteToMs (99, {}, limit), 4000.0),
           "an index outside the list counts as its nearest end");
}
}

int main()
{
    testSteps();
    testNoteToMs();
    testFallbackTempo();
    testLimit();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
