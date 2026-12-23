#pragma once
#include <array>
#include <cmath>
/** Every setting of ARCHIVE, one line each. */
namespace archive
{
enum class Unit { percent, years, db, ms, toggle, choice, number };
struct ParamDef { const char* id; const char* name; Unit unit; float min, max, def; const char* choices; const char* tip; };
namespace id { enum { decay, tape, copies, dust, gaps, bleach, warp, room, mix, level, release, loop, source, key, tempo, bars, find, count }; }
inline const std::array<ParamDef, id::count>& paramDefs()
{
    static const std::array<ParamDef, id::count> d { {
        { "decay",   "Decay",   Unit::years,   0, 100, 37, "", "How old the find is. The end goes first." },
        { "tape",    "Tape",    Unit::percent, 0, 100, 42, "", "Saturation and dull heads" },
        { "copies",  "Copies",  Unit::percent, 0, 100, 55, "", "A copy of a copy of a copy: coarser each time" },
        { "dust",    "Dust",    Unit::percent, 0, 100, 30, "", "Crackle and hiss, only while something plays" },
        { "gaps",    "Gaps",    Unit::percent, 0, 100, 22, "", "Holes in the tape and grooves that stick" },
        { "bleach",  "Bleach",  Unit::percent, 0, 100, 48, "", "Highs and lows fade" },
        { "warp",    "Warp",    Unit::percent, 0, 100, 35, "", "The motor loses its way" },
        { "room",    "Room",    Unit::percent, 0, 100, 60, "", "The place where it lay" },
        { "mix",     "Mix",     Unit::percent, 0, 100, 100, "", "Between the fresh recording and the old one" },
        { "level",   "Level",   Unit::db,    -48,   6,  0, "", "Volume. Drag up or down." },
        { "release", "Release", Unit::ms,      5, 4000, 140, "", "How long a piece rings after the key" },
        { "loop",    "Loop",    Unit::toggle,  0,   1,  1, "", "" },
        { "source",  "Source",  Unit::choice,  0,   5,  0, "Choir|Strings|Piano|Music box|Organ|Voice", "" },
        { "key",     "Key",     Unit::choice,  0,  12,  0, "As found|C|C#|D|Eb|E|F|F#|G|Ab|A|Bb|B", "" },
        { "tempo",   "Tempo",   Unit::choice,  0,   1,  1, "As found|Follow the song", "" },
        { "bars",    "Bars",    Unit::choice,  0,   1,  1, "4|8", "" },
        { "find",    "Find no.", Unit::number, 0, 9999, 417, "", "" } } };
    return d;
}
} // namespace archive
