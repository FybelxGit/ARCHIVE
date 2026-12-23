#pragma once
// Plays a find: pads 36-43 its eight pieces, 44-51 the same pieces backwards, from 52 the whole find in tune (60 = as found).
#include "Decay.h"
namespace archive
{
using FindPtr = std::shared_ptr<const Find>;
class Engine
{
public:
    static constexpr int kPieces = 8, kPadLow = 36, kBackLow = 44, kKeysLow = 52, kRoot = 60;
    void prepare (double rate) { sr = rate; decay.prepare (rate); for (auto& v : voices) v = {}; lim = 1; }
    /** the caller keeps every find alive until no voice can hold it */
    void setFind (FindPtr f) { if (f == find) return; find = f; for (auto& v : voices) if (v.f != nullptr) v.kill = true; }
    const FindPtr& current() const { return find; }
    bool uses (const Find* f) const { if (find.get() == f) return true; for (auto& v : voices) if (v.f.get() == f) return true; return false; }
    Ages ages; float level = 1, release = 0.12f; bool loop = true;
    void noteOn (int note, float vel)
    {
        if (find == nullptr || note < kPadLow) return; Voice* v = nullptr; for (auto& q : voices) if (q.f == nullptr) { v = &q; break; } if (v == nullptr) { v = &voices[0]; for (auto& q : voices) if (q.age < v->age) v = &q; }
        *v = {}; v->f = find; v->note = note; v->age = ++clock; v->gain = 0.25f + 0.75f * vel * vel; const double L = find->len;
        if (note < kKeysLow) { const bool back = note >= kBackLow; const int k = (note - kPadLow) % 8; v->a = L * k / 8; v->b = L * (k + 1) / 8; v->inc = back ? -1.0 : 1.0; v->pos = back ? v->b - 1 : v->a; v->piece = k; }
        else { v->a = 0; v->b = L; v->pos = 0; v->inc = std::exp2 ((note - kRoot) / 12.0) ; v->whole = true; }
        v->inc *= find->sr / sr; for (auto& q : voices) if (&q != v && q.f != nullptr && q.note == note) q.kill = true;
    }
    void noteOff (int note) { for (auto& v : voices) if (v.f != nullptr && v.note == note && ! v.held) { if (sustain) v.wait = true; else v.off = true; } }
    void setSustain (bool on) { sustain = on; if (! on) for (auto& v : voices) if (v.wait) v.off = true; }
    void allOff() { for (auto& v : voices) v.off = true; }
    void panic() { for (auto& v : voices) v.kill = true; decay.reset(); }
    void bend (float semis) { bendTo = std::exp2 (semis / 12.0); }
    void render (float* L, float* R, int n)
    {
        std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); const float att = 1 - std::exp (-1 / (0.0012f * (float) sr)), rel = std::exp (-1 / (std::max (0.004f, release * 0.35f) * (float) sr)), quick = std::exp (-1 / (0.004f * (float) sr)); bool on = false; unsigned pieces = 0; int newest = -1; double where = place;
        for (auto& v : voices)
        {
            if (v.f == nullptr) continue; const auto* pl = v.f->L.data(); const auto* pr = v.f->R.data(); const int len = v.f->len; const double fade = 0.004 * v.f->sr;
            for (int i = 0; i < n; ++i)
            {
                if (v.kill) v.amp *= quick; else if (v.off) v.amp *= rel; else v.amp += (1 - v.amp) * att; if ((v.off || v.kill) && v.amp < 0.0003f) { v.f.reset(); break; }
                float e = 1; if (! (v.whole && loop)) { const double left = v.inc > 0 ? v.b - v.pos : v.pos - v.a; if (left <= 1) { v.f.reset(); break; } if (left < fade) e = (float) (left / fade); }
                const int k = (int) v.pos; const float t = (float) (v.pos - k); auto at = [len] (const float* p, int q) { return p[(size_t) (q < 0 ? q + len : q >= len ? q - len : q)]; }; auto rd = [&] (const float* p) { const float a = at (p, k - 1), b = at (p, k), c = at (p, k + 1), d = at (p, k + 2); return (((0.5f * (d - a) + 1.5f * (b - c)) * t + a - 2.5f * b + 2 * c - 0.5f * d) * t + 0.5f * (c - a)) * t + b; };
                const float g = v.amp * v.gain * e; L[i] += rd (pl) * g; R[i] += rd (pr) * g; v.pos += v.inc * bendTo; if (v.whole && loop) while (v.pos >= len) v.pos -= len;
            }
            if (v.f == nullptr) continue; on = true; if (v.piece >= 0) pieces |= 1u << v.piece; if (v.age > newest) { newest = v.age; where = v.pos / len; }
        }
        place = where; decay.process (L, R, n, ages, (float) place, on); const float g = level;
        for (int i = 0; i < n; ++i) { lev += (g - lev) * 0.002f; float l = L[i] * lev, r = R[i] * lev; const float pk = std::max (std::abs (l), std::abs (r)); const float want = pk > 0.89f ? 0.89f / pk : 1.0f; lim = want < lim ? want : lim + (want - lim) * 0.00008f; L[i] = l * lim; R[i] = r * lim; }
        uiPlace.store (on ? (float) place : -1.0f); uiPieces.store (pieces);
    }
    std::atomic<float> uiPlace { -1 }; std::atomic<unsigned> uiPieces { 0 }; Decay decay;
private:
    struct Voice { FindPtr f; double pos = 0, inc = 1, a = 0, b = 0; float amp = 0, gain = 1; int note = 0, piece = -1, age = 0; bool off = false, kill = false, wait = false, whole = false, held = false; };
    std::array<Voice, 20> voices; FindPtr find; double sr = 48000, bendTo = 1, place = 0; int clock = 0; bool sustain = false; float lim = 1, lev = 0;
};
} // namespace archive
