#pragma once

#include <algorithm>
#include <array>
#include <cmath>

/**
    TempoSync

    The note values the Stop and Start faders step through when SYNC is on,
    and their length in milliseconds at a tempo. Plain C++ with no host or
    JUCE plumbing, so the processor, the editor and the tests share it.

    A host's tempo counts quarter notes per minute whatever the time
    signature, so 1/4 is always 60000 / bpm ms. A bar is as long as the time
    signature makes it: four quarter notes in 4/4, three in 3/4 or 6/8.
*/
namespace TempoSync
{
    /** One step: its name, and its length either in quarter notes or, for
        the bar steps, in bars (quarters is then 0). */
    struct Note
    {
        const char* name;
        double      quarters;
        int         bars;
    };

    /** The steps, shortest first (in 4/4). Plain, dotted (D, 1.5x) and
        triplet (T, 2/3x) values from 1/32 to 1/2, then one and two bars. */
    inline constexpr std::array<Note, 15> notes {{
        { "1/32",   0.125,       0 },
        { "1/16T",  1.0 / 6.0,   0 },
        { "1/16",   0.25,        0 },
        { "1/8T",   1.0 / 3.0,   0 },
        { "1/16D",  0.375,       0 },
        { "1/8",    0.5,         0 },
        { "1/4T",   2.0 / 3.0,   0 },
        { "1/8D",   0.75,        0 },
        { "1/4",    1.0,         0 },
        { "1/2T",   4.0 / 3.0,   0 },
        { "1/4D",   1.5,         0 },
        { "1/2",    2.0,         0 },
        { "1/2D",   3.0,         0 },
        { "1 Bar",  0.0,         1 },
        { "2 Bars", 0.0,         2 },
    }};

    inline constexpr int numNotes = (int) notes.size();

    /** Where a step is in the list. */
    inline constexpr int indexOf (const char* name)
    {
        for (int i = 0; i < numNotes; ++i)
        {
            const char* a = notes[(size_t) i].name;
            const char* b = name;
            while (*a != 0 && *a == *b) { ++a; ++b; }
            if (*a == 0 && *b == 0)
                return i;
        }
        return -1;
    }

    /** The defaults: a beat to stop, half a beat to start, close to the
        500 ms / 300 ms defaults at 120 bpm. */
    inline constexpr int defaultStopNote  = indexOf ("1/4");
    inline constexpr int defaultStartNote = indexOf ("1/8");

    /** The tempo when the host gives none (or a nonsensical one). */
    inline constexpr double fallbackBpm = 120.0;

    /** The tempo and time signature a note value is measured against. A
        host reports any of them only if it knows them. */
    struct Tempo
    {
        double bpm         = fallbackBpm;
        int    numerator   = 4;
        int    denominator = 4;
    };

    /** A step's length in quarter notes, in this time signature (4/4 if it
        makes no sense). */
    inline double quarterNotes (int index, int numerator, int denominator) noexcept
    {
        const auto& note = notes[(size_t) std::clamp (index, 0, numNotes - 1)];
        if (note.bars == 0)
            return note.quarters;

        if (numerator <= 0 || denominator <= 0)
        {
            numerator   = 4;
            denominator = 4;
        }
        return note.bars * numerator * 4.0 / denominator;
    }

    /** A step's length in ms at this tempo, kept within [1, maxMs]. A tempo
        that isn't a positive, finite number counts as fallbackBpm. */
    inline double noteToMs (int index, const Tempo& tempo, double maxMs) noexcept
    {
        const double bpm = std::isfinite (tempo.bpm) && tempo.bpm > 0.0 ? tempo.bpm : fallbackBpm;
        const double ms  = quarterNotes (index, tempo.numerator, tempo.denominator) * 60000.0 / bpm;
        return std::clamp (ms, 1.0, std::max (1.0, maxMs));
    }
}
