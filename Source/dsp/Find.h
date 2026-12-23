#pragma once
// A find: a short recording that never existed. A number (the seed) decides what was played; everything here is
// deterministic, so No. 0417 is the same on every machine. No JUCE, no samples: every sound is synthesised.
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace archive
{
constexpr float kPi = 3.14159265f, kTau = 6.28318531f;
struct Rng
{
    uint64_t s; explicit Rng (uint64_t x) : s (x * 0x9E3779B97F4A7C15ull + 0x1234567ull) { next(); next(); }
    uint64_t next() { uint64_t z = (s += 0x9E3779B97F4A7C15ull); z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull; z = (z ^ (z >> 27)) * 0x94D049BB133111EBull; return z ^ (z >> 31); }
    float f() { return (float) (next() >> 40) * (1.0f / 16777216.0f); }
    float in (float a, float b) { return a + (b - a) * f(); }
    int n (int k) { return (int) (next() % (uint64_t) k); }
    bool chance (float p) { return f() < p; }
};
enum Source { sChoir, sStrings, sPiano, sBox, sOrgan, sVoice, kSources };
inline const char* sourceName (int s) { static const char* n[] { "Choir", "Strings", "Piano", "Music box", "Organ", "Voice" }; return n[std::clamp (s, 0, kSources - 1)]; }

struct Spec
{
    int seed = 417, source = 0, key = -1, bars = 8;    // key -1: as found
    double bpm = 0;                                    // 0: as found
    bool operator== (const Spec& o) const { return seed == o.seed && source == o.source && key == o.key && bars == o.bars && std::abs (bpm - o.bpm) < 0.005; }
};
struct Note { float t, len, pitch, vel; int part; };   // beats; part 0 chords, 1 melody, 2 bass
struct Score { int key = 0, mode = 0, bars = 8; float bpm = 84; std::vector<Note> notes; };
struct Find
{
    Spec spec; Score score; double sr = 48000; int len = 0; std::vector<float> L, R;
    std::array<float, 256> shape {};                   // loudness along the find, 0..1
    std::string keyName() const { static const char* k[] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; static const char* m[] { " minor", " dorian", " phrygian" }; return std::string (k[score.key]) + m[score.mode]; }
};
/** "Winter Choir" and "found in a flooded chapel" */
inline std::pair<std::string, std::string> titleOf (int seed, int source)
{
    Rng r ((uint64_t) seed * 31 + 7);
    static const char* a[] { "Winter", "Pale", "Drowned", "Second", "Quiet", "Northern", "Last", "Ashen", "Hollow", "Early", "Salt", "Blind", "Slow", "Lost", "Evening", "Unsent", "Frozen", "Distant", "Small", "Velvet", "Iron", "Nameless", "Late", "White" };
    static const char* n[kSources][6] { { "Choir", "Vespers", "Hymn", "Psalm", "Voices", "Mass" }, { "Strings", "Adagio", "Quartet", "Lament", "Elegy", "Overture" }, { "Piano", "Nocturne", "Waltz", "Etude", "Letter", "Prelude" }, { "Music Box", "Lullaby", "Carousel", "Toy", "Clockwork", "Ballerina" }, { "Organ", "Chorale", "Harmonium", "Processional", "Requiem", "Bellows" }, { "Voice", "Aria", "Song", "Serenade", "Prayer", "Refrain" } };
    static const char* w[] { "found in a flooded chapel", "found under the stage", "cut from a burnt reel", "taped over in 1974", "found in a sealed attic", "sent without an address", "left in a dead radio", "kept in a tin box", "found behind the altar", "washed up at low tide", "copied from a copy", "bought with a broken lamp", "found in a snowed-in cabin", "played once in 1931", "left at the lost property", "recorded through a wall", "found in a closed cinema", "buried with the garden", "saved from the salt mine", "found between two stations", "heard on a night ferry", "forgotten in a coat", "taken from an empty hotel", "found in the seventh drawer" };
    const int i = r.n (24); r.n (6); const int j = Rng ((uint64_t) seed * 77 + (uint64_t) source).n (6), k = r.n (24);
    if (seed == 417) return { std::string ("Winter ") + n[source][0], w[0] };
    return { std::string (a[i]) + " " + n[source][j], w[k] };
}

// ------------------------------------------------------------ composing
inline Score compose (const Spec& spec)
{
    Rng r ((uint64_t) spec.seed + 1000003ull); Score s; s.bars = spec.bars; const int src = spec.source;
    s.bpm = (float) (66 + r.n (31)); s.key = r.n (12); { const float m = r.f(); s.mode = m < 0.68f ? 0 : m < 0.86f ? 1 : 2; }
    if (spec.seed == 417) { s.bpm = 84; s.key = 6; s.mode = 0; }
    if (spec.bpm > 0) s.bpm = (float) spec.bpm; if (spec.key >= 0) s.key = spec.key;
    static const int scales[3][7] { { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 } };
    static const int prog[14][4] { { 0, 5, 2, 6 }, { 0, 3, 5, 4 }, { 0, 5, 3, 4 }, { 0, 2, 5, 3 }, { 0, 6, 5, 4 }, { 5, 6, 0, 0 }, { 0, 0, 5, 6 }, { 0, 3, 0, 4 }, { 5, 2, 0, 6 }, { 0, 4, 5, 3 }, { 3, 0, 5, 2 }, { 0, 5, 0, 6 }, { 5, 3, 0, 4 }, { 0, 2, 3, 5 } };
    const int* sc = scales[s.mode]; auto deg = [sc] (int d) { const int o = (int) std::floor (d / 7.0f); return sc[d - o * 7] + 12 * o; };
    const int* pr = prog[r.n (s.mode == 2 ? 6 : 14)]; const int rich = r.n (3); const bool raise = s.mode == 0 && r.chance (0.35f);   // the leading note of the fifth chord
    const float centre = src == sBox ? 72.0f : src == sPiano ? 58.0f : src == sVoice ? 57.0f : 60.0f; const float base = 48.0f + (float) (s.key > 6 ? s.key - 12 : s.key);
    auto add = [&s] (float t, float l, float p, float v, int part) { s.notes.push_back ({ t, l, p, std::clamp (v, 0.05f, 1.0f), part }); };
    // chords, voiced close to the one before
    std::vector<float> last; std::vector<std::vector<float>> chords;
    for (int b = 0; b < s.bars; ++b)
    {
        int d = pr[b % 4]; if (s.bars == 8 && b == 7 && r.chance (0.5f)) d = r.chance (0.5f) ? 4 : 6;
        std::vector<float> pc { base + (float) deg (d), base + (float) deg (d + 2) + (raise && d == 4 ? 1.0f : 0.0f), base + (float) deg (d + 4) };
        if (rich >= 1 && ! (raise && d == 4)) pc.push_back (base + (float) deg (d + 6)); if (rich == 2) pc[0] = base + (float) deg (d + 8);
        std::vector<float> v; size_t i = 0;
        for (auto p : pc) { const float to = last.size() > i ? last[i] : centre + ((float) i - 1.5f) * 4.5f; while (p < to - 6) p += 12; while (p > to + 6) p -= 12; v.push_back (p); ++i; }
        std::sort (v.begin(), v.end()); for (size_t k = 1; k < v.size(); ++k) if (v[k] - v[k - 1] < 1.5f) v[k] += 12; std::sort (v.begin(), v.end());
        last = v; for (auto& p : last) p += (centre + 1.5f - p) * 0.0f; chords.push_back (v); const float root = base + (float) deg (d) - 12.0f - (base + (float) deg (d) > 55 ? 12.0f : 0.0f);
        const float T = (float) b * 4.0f; const bool two = s.bars == 8 && b % 2 == 1;
        if (src == sPiano || src == sBox)
        {   // broken chords
            static const int pat[5][8] { { 0, 1, 2, 3, 2, 1, 2, 1 }, { 0, 2, 1, 2, 3, 2, 1, 2 }, { 0, 1, 2, 1, 3, 1, 2, 1 }, { 0, -1, 2, 1, -1, 3, 2, -1 }, { 0, -1, 1, 2, -1, 2, 1, -1 } }; const int* pt = pat[(spec.seed / 3 + (two ? 1 : 0)) % 5];
            for (int k = 0; k < 8; ++k) if (pt[k] >= 0) add (T + (float) k * 0.5f + r.in (0, 0.02f), src == sBox ? 1.6f : 1.4f, v[(size_t) pt[k] % v.size()] + (pt[k] >= (int) v.size() ? 12.0f : 0.0f), 0.36f + 0.16f * (k % 4 == 0) + r.in (-0.05f, 0.05f), 0);
            if (src == sPiano) { add (T, 3.8f, root, 0.5f, 2); if (r.chance (0.4f)) add (T + 2, 1.9f, root + 7, 0.34f, 2); }
        }
        else if (src == sStrings && spec.seed % 3 == 1) { for (int k = 0; k < 8; ++k) for (auto p : v) add (T + (float) k * 0.5f + r.in (0, 0.02f), k % 4 == 3 ? 0.42f : 0.28f, p, 0.42f + (k % 4 == 0 ? 0.2f : 0.0f), 0); add (T, 3.9f, root, 0.55f, 2); }
        else { size_t k = 0; for (auto p : v) { add (T + 0.02f * (float) k++, 3.96f, p, 0.42f + r.in (-0.04f, 0.06f), 0); } if (src != sVoice) add (T, 3.9f, root + (src == sChoir ? 12.0f : 0.0f), 0.5f, 2); }
    }
    // melody: a two-bar motif, answered, left, and brought home
    static const float rh[9][6] { { 0, 1.5f, 2, 3, -1, -1 }, { 0, 0.5f, 1.5f, 3, -1, -1 }, { 0, 1, 2.5f, -1, -1, -1 }, { 0, 2, 3, 3.5f, -1, -1 }, { 0.5f, 1.5f, 2.5f, 3.5f, -1, -1 }, { 0, 0.75f, 1.5f, 2.5f, 3, -1 }, { 0, 1.5f, 3, -1, -1, -1 }, { 1, 1.5f, 2, 3, -1, -1 }, { 0, 0.75f, 1.5f, 2.25f, 3, 3.5f } };
    struct M { float t; int d; }; auto motif = [&r] { std::vector<M> m; int d = 2 * r.n (4); for (int b = 0; b < 2; ++b) { const float* q = rh[r.n (9)]; for (int k = 0; k < 6 && q[k] >= 0; ++k) { if (b == 1 && k > 2 && r.chance (0.5f)) break; m.push_back ({ (float) b * 4 + q[k], d }); d += r.chance (0.62f) ? (r.chance (0.5f) ? 1 : -1) : (r.chance (0.5f) ? 2 : -2) + (r.chance (0.15f) ? 2 : 0); d = std::clamp (d, -3, 9); } } return m; };
    const auto A = motif(), B = motif(); const float top = src == sVoice ? 60.0f : src == sChoir ? 72.0f : src == sBox ? 84.0f : 72.0f; float mb = base + 12; while (mb < top - 6) mb += 12; while (mb > top + 6) mb -= 12;
    const bool sparse = (src == sChoir || src == sOrgan) && r.chance (0.6f);
    for (int h = 0; h < s.bars / 2; ++h)
    {
        const auto& m = (h % 4 == 2) ? B : A; const int shift = h % 4 == 1 ? (r.chance (0.5f) ? 1 : -1) : 0;
        for (size_t i = 0; i < m.size(); ++i)
        {
            const float t = m[i].t; const float next = i + 1 < m.size() ? m[i + 1].t : 8.0f; if (sparse && std::fmod (t, 1.0f) != 0.0f) continue;
            float p = mb + (float) deg (m[i].d + shift); const auto& ch = chords[(size_t) std::min (s.bars - 1, h * 2 + (int) (t / 4))];
            if (std::fmod (t, 2.0f) == 0.0f || next - t > 1.4f) { float best = 99, bp = p; for (auto c : ch) for (int o = -3; o <= 3; ++o) { const float q = c + 12.0f * (float) o; if (std::abs (q - p) < best) { best = std::abs (q - p); bp = q; } } p = bp; }
            float l = std::min (next - t, src == sVoice || src == sStrings || src == sChoir ? 3.4f : 2.6f); if (next - t > 3) l *= 0.86f;
            add ((float) h * 8 + t + r.in (-0.012f, 0.022f), l * 0.99f, p, 0.68f + (std::fmod (t, 4.0f) == 0.0f ? 0.12f : 0.0f) + r.in (-0.08f, 0.08f), 1);
        }
    }
    for (auto& n : s.notes) n.t = std::max (0.0f, n.t);
    return s;
}

// ------------------------------------------------------------ playing
struct Buf { std::vector<float> L, R; int loop; void add (int i, float l, float r) { if (i >= loop) i %= loop; L[(size_t) i] += l; R[(size_t) i] += r; } };   // tails run on into the beginning
struct Bp { float a = 0, b1 = 0, b2 = 0, z1 = 0, z2 = 0; void set (float f, float q, float sr) { const float w = kTau * std::min (f, sr * 0.45f) / sr, al = std::sin (w) / (2 * q), n = 1 / (1 + al); a = al * n; b1 = -2 * std::cos (w) * n; b2 = (1 - al) * n; } float operator() (float x) { const float y = a * x + z1; z1 = z2 - b1 * y; z2 = -a * x - b2 * y; return y; } };
inline float blep (float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
inline float hz (float p) { return 440.0f * std::exp2 ((p - 69.0f) / 12.0f); }
/** vowels: oo oh ah eh ee, four formants each */
inline void vowel (float x, float shift, Bp* f, float* g, float sr)
{
    static const float F[5][4] { { 330, 720, 2550, 3500 }, { 460, 820, 2700, 3500 }, { 740, 1160, 2800, 3650 }, { 480, 1750, 2650, 3700 }, { 300, 2150, 2950, 3800 } }, G[5][4] { { 1, .34f, .05f, .02f }, { 1, .55f, .07f, .03f }, { 1, .72f, .22f, .10f }, { 1, .45f, .24f, .10f }, { 1, .26f, .22f, .13f } };
    x = std::clamp (x, 0.0f, 3.999f); const int i = (int) x; const float t = x - (float) i; static const float Q[4] { 7, 9, 13, 15 };
    for (int k = 0; k < 4; ++k) { f[k].set ((F[i][k] + (F[i + 1][k] - F[i][k]) * t) * shift, Q[k], sr); g[k] = G[i][k] + (G[i + 1][k] - G[i][k]) * t; }
}
inline void sing (Buf& o, float sr, int at, int n, float pitch, float from, float vel, int people, float pan, float width, float vw0, float vw1, float breath, Rng& r, float gain, float attack, float rel)
{
    struct P { float ph, det, vr, vd, vp, l, r, d; }; std::vector<P> ps; const float shift = pitch < 55 ? 0.86f : pitch > 70 ? 1.13f : 1.0f;
    for (int i = 0; i < people; ++i) { const float pp = std::clamp (pan + r.in (-width, width), -1.0f, 1.0f); ps.push_back ({ r.f(), people > 1 ? r.in (-0.11f, 0.11f) : 0.0f, r.in (4.6f, 5.9f), r.in (0.12f, 0.26f), r.f() * kTau, std::cos ((pp + 1) * kPi / 4), std::sin ((pp + 1) * kPi / 4), r.in (0, 0.05f) }); }
    Bp fl[4], fr[4]; float g[4] {}; const int R = (int) (rel * sr), N = n + R; float tl = 0, tr = 0, nl = 0; const float norm = gain * vel / std::sqrt ((float) people); std::vector<float> inc ((size_t) people); float wob = 0, wt = 0;
    const float bright = 0.10f + 0.16f * vel;
    for (int i = 0; i < N; ++i)
    {
        const float t = (float) i / sr;
        if (i % 32 == 0)
        {
            const float u = std::min (1.0f, (float) i / (float) n); vowel (vw0 + (vw1 - vw0) * (0.5f - 0.5f * std::cos (u * kPi)), shift, fl, g, sr); for (int k = 0; k < 4; ++k) { fr[k].a = fl[k].a; fr[k].b1 = fl[k].b1; fr[k].b2 = fl[k].b2; }
            wt += (r.in (-0.10f, 0.10f) - wt) * 0.02f; wob = wt; const float glide = (from - pitch) * std::exp (-t / 0.045f) - 0.35f * std::exp (-t / 0.07f) * (from == pitch), vib = std::min (1.0f, std::max (0.0f, (t - 0.25f) / 0.5f));
            for (int k = 0; k < people; ++k) inc[(size_t) k] = hz (pitch + glide + wob + ps[(size_t) k].det + vib * ps[(size_t) k].vd * std::sin (ps[(size_t) k].vp + t * ps[(size_t) k].vr * kTau)) / sr;
        }
        float a = 0, b = 0; for (int k = 0; k < people; ++k) { auto& p = ps[(size_t) k]; if (t < p.d) continue; p.ph += inc[(size_t) k]; if (p.ph >= 1) p.ph -= 1; const float s = 2 * p.ph - 1 - blep (p.ph, inc[(size_t) k]); a += s * p.l; b += s * p.r; }
        nl += (r.f() - 0.5f - nl) * 0.5f; const float br = nl * breath; tl += (a - tl) * bright; tr += (b - tr) * bright; float l = 0, q = 0; for (int k = 0; k < 4; ++k) { l += fl[k] (tl + br) * g[k]; q += fr[k] (tr + br) * g[k]; }
        const float e = (1 - std::exp (-t / attack)) * (i < n ? 1.0f : std::exp (-(float) (i - n) / (rel * sr * 0.28f))) * std::min (1.0f, (float) (N - i) / 200.0f); o.add (at + i, l * e * norm, q * e * norm);
    }
}
inline void bow (Buf& o, float sr, int at, int n, float pitch, float vel, int people, float pan, Rng& r, float gain, bool shrt)
{
    struct P { float ph, det, vr, vp, l, r; }; std::vector<P> ps; for (int i = 0; i < people; ++i) { const float pp = std::clamp (pan + r.in (-0.45f, 0.45f), -1.0f, 1.0f); ps.push_back ({ r.f(), r.in (-0.10f, 0.10f), r.in (4.8f, 6.2f), r.f() * kTau, std::cos ((pp + 1) * kPi / 4), std::sin ((pp + 1) * kPi / 4) }); }
    Bp b1l, b1r, b2l, b2r, b3l, b3r; for (auto* f : { &b1l, &b1r }) f->set (285, 3.0f, sr); for (auto* f : { &b2l, &b2r }) f->set (520, 2.6f, sr); for (auto* f : { &b3l, &b3r }) f->set (2400, 1.4f, sr);
    const float att = shrt ? 0.018f : 0.13f, rel = shrt ? 0.10f : 0.32f; const int R = (int) (rel * 4 * sr), N = n + R; std::vector<float> inc ((size_t) people); float l1 = 0, r1 = 0, l2 = 0, r2 = 0, hp = 0, nz = 0, c = 0.2f; const float norm = gain * vel / std::sqrt ((float) people);
    for (int i = 0; i < N; ++i)
    {
        const float t = (float) i / sr, e = (1 - std::exp (-t / att)) * (i < n ? 1.0f : std::exp (-(float) (i - n) / (rel * sr))) * std::min (1.0f, (float) (N - i) / 200.0f);
        if (i % 32 == 0) { const float v = std::min (1.0f, t / 0.6f); for (int k = 0; k < people; ++k) inc[(size_t) k] = hz (pitch + ps[(size_t) k].det + 0.17f * v * std::sin (ps[(size_t) k].vp + t * ps[(size_t) k].vr * kTau)) / sr; const float fc = (700 + 3800 * vel * e + hz (pitch) * 1.5f) * (shrt ? 0.8f + std::exp (-t / 0.04f) : 1.0f); c = 1 - std::exp (-kTau * std::min (fc, 9000.0f) / sr); }
        float a = 0, b = 0; for (int k = 0; k < people; ++k) { auto& p = ps[(size_t) k]; p.ph += inc[(size_t) k]; if (p.ph >= 1) p.ph -= 1; const float s = 2 * p.ph - 1 - blep (p.ph, inc[(size_t) k]); a += s * p.l; b += s * p.r; }
        nz = r.f() - 0.5f; hp += (nz - hp) * 0.25f; const float bn = (nz - hp) * 0.10f * (0.4f + std::exp (-t / 0.05f)); l1 += (a + bn - l1) * c; r1 += (b + bn - r1) * c; l2 += (l1 - l2) * c; r2 += (r1 - r2) * c;
        o.add (at + i, (l2 * 0.42f + b1l (l2) * 0.55f + b2l (l2) * 0.4f + b3l (l1) * 0.35f) * e * norm, (r2 * 0.42f + b1r (r2) * 0.55f + b2r (r2) * 0.4f + b3r (r1) * 0.35f) * e * norm);
    }
}
/** a sum of dying sines; each one is a rotating pointer */
inline void ring (Buf& o, float sr, int at, float f, float a, float tau, float pan, float ph, int hold, float damp)
{
    if (f > sr * 0.45f || a < 1e-5f) return; const float w = kTau * f / sr, c = std::cos (w), s = std::sin (w), d = std::exp (-1 / (tau * sr)), d2 = std::exp (-1 / (damp * sr)), l = std::cos ((pan + 1) * kPi / 4), r = std::sin ((pan + 1) * kPi / 4); float x = std::sin (ph) * a, y = std::cos (ph) * a, e = 1; const int N = std::min ((int) (tau * 6.5f * sr), o.loop * 2), up = (int) (0.0016f * sr);
    for (int i = 0; i < N; ++i) { const float g = i < up ? (float) i / (float) up : 1.0f; o.add (at + i, x * l * g, x * r * g); const float k = i < hold ? d : d2; const float nx = (x * c + y * s) * k; y = (y * c - x * s) * k; x = nx; e *= k; if (e < 0.0008f) break; }
}
inline void hammer (Buf& o, float sr, int at, int n, float pitch, float vel, Rng& r, float gain)
{
    const float f = hz (pitch), B = 0.00018f * std::exp2 ((pitch - 48) / 14.0f), pan = std::clamp ((pitch - 62) / 40.0f, -0.7f, 0.7f), T = 3.4f * std::exp2 (-(pitch - 48) / 17.0f), soft = 900 + 3300 * vel * vel;
    for (int k = 1; k <= 22; ++k) { const float fk = f * (float) k * std::sqrt (1 + B * (float) (k * k)); if (fk > 9000) break; const float a = gain * vel * std::abs (std::sin (kPi * (float) k * 0.123f)) / std::pow ((float) k, 0.75f) * std::exp (-fk / soft), tk = T / (1 + 0.16f * (float) k); const float ph = r.f() * kTau; ring (o, sr, at, fk, a * 0.62f, tk * 0.55f, pan - 0.1f, ph, n, 0.11f); if (k < 8) ring (o, sr, at, fk * 1.0006f, a * 0.5f, tk * 1.9f, pan + 0.12f, ph + 0.4f, n, 0.11f); }
    float z = 0, z2 = 0; const int N = (int) (0.09f * sr); for (int i = 0; i < N; ++i) { z += (r.f() - 0.5f - z) * 0.09f; z2 += (z - z2) * 0.09f; const float v = z2 * 1.5f * gain * vel * std::exp (-(float) i / (0.016f * sr)); o.add (at + i, v, v); }
}
inline void comb (Buf& o, float sr, int at, float pitch, float vel, Rng& r, float gain)
{
    const float f = hz (pitch), pan = std::clamp ((pitch - 80) / 30.0f, -0.6f, 0.6f), T = 1.7f * std::exp2 (-(pitch - 72) / 22.0f); static const float q[6] { 1, 2.003f, 3.01f, 5.42f, 6.27f, 11.3f }, a[6] { 1, 0.16f, 0.07f, 0.10f, 0.14f, 0.05f }, d[6] { 1, 0.5f, 0.4f, 0.16f, 0.12f, 0.05f };
    for (int k = 0; k < 6; ++k) ring (o, sr, at, f * q[k] * (1 + r.in (-0.0008f, 0.0008f)), gain * vel * a[k], T * d[k], pan + r.in (-0.2f, 0.2f), r.f() * kTau, 1 << 30, 1);
    float z = 0; for (int i = 0; i < (int) (0.012f * sr); ++i) { const float x = r.f() - 0.5f; z += (x - z) * 0.4f; const float v = (x - z) * 0.16f * gain * vel * std::exp (-(float) i / (0.0025f * sr)); o.add (at + i, v, v); }
}
inline void reed (Buf& o, float sr, int at, int n, float pitch, float vel, Rng& r, float gain)
{
    static const float oct[3] { 0, 12, -12 }, lev[3] { 1, 0.42f, 0.30f }; const int R = (int) (0.22f * sr), N = n + R; float ph[6], det[6]; for (int k = 0; k < 6; ++k) { ph[k] = r.f(); det[k] = r.in (-0.07f, 0.07f); } Bp a, b; a.set (620, 1.2f, sr); b.set (1500, 1.6f, sr); float l1 = 0, r1 = 0, nz = 0, inc[6] {}, pw = 0.32f, beat = r.f() * kTau; const float pan = std::clamp ((pitch - 60) / 50.0f, -0.4f, 0.4f);
    for (int i = 0; i < N; ++i)
    {
        const float t = (float) i / sr; if (i % 32 == 0) { for (int k = 0; k < 6; ++k) inc[k] = hz (pitch + oct[k / 2] + det[k] - 0.25f * std::exp (-t / 0.05f)) / sr; }
        float s[2] { 0, 0 }; for (int k = 0; k < 6; ++k) { ph[k] += inc[k]; if (ph[k] >= 1) ph[k] -= 1; float q = ph[k] + pw; if (q >= 1) q -= 1; s[k & 1] += lev[k / 2] * ((ph[k] - blep (ph[k], inc[k]) * 0.5f) - (q - blep (q, inc[k]) * 0.5f)) * 0.9f; }
        nz += (r.f() - 0.5f - nz) * 0.3f; const float wind = nz * (0.05f + 0.25f * std::exp (-t / 0.04f)), e = (1 - std::exp (-t / 0.055f)) * (i < n ? 1.0f : std::exp (-(float) (i - n) / (0.05f * sr))) * std::min (1.0f, (float) (N - i) / 200.0f) * (1 + 0.07f * std::sin (beat + t * 5.1f * kTau)); l1 += (s[0] + wind - l1) * 0.22f; r1 += (s[1] + wind - r1) * 0.22f; const float m = a (l1 + r1) * 0.5f + b (l1 + r1) * 0.35f;
        o.add (at + i, (l1 * 0.6f + m) * e * vel * gain * (1 - pan), (r1 * 0.6f + m) * e * vel * gain * (1 + pan));
    }
}
/** the room it was recorded in: small, warm, always there */
inline void smallRoom (Buf& b, float sr, float wet)
{
    static const int cl[2][6] { { 1116, 1188, 1277, 1356, 1422, 1491 }, { 1139, 1211, 1300, 1379, 1445, 1514 } }, al[3] { 556, 441, 225 }; const size_t N = b.L.size(); std::vector<float> out (N);
    for (int c = 0; c < 2; ++c)
    {
        auto& x = c ? b.R : b.L; const auto& y = c ? b.L : b.R; std::vector<std::vector<float>> d (6), a (3); size_t pi[6] {}, qi[3] {}; float lp[6] {}, hp = 0; for (int k = 0; k < 6; ++k) d[(size_t) k].assign ((size_t) ((float) cl[c][k] * sr / 44100.0f * 1.35f), 0.0f); for (int k = 0; k < 3; ++k) a[(size_t) k].assign ((size_t) ((float) al[k] * sr / 44100.0f), 0.0f);
        for (int pass = 0; pass < 2; ++pass) for (size_t i = pass ? 0 : (N > (size_t) sr * 2 ? N - (size_t) sr * 2 : 0); i < N; ++i)     // warm up on the last two seconds: the loop has no seam
        {
            const float in = (x[i] * 0.7f + y[i] * 0.3f) * 0.16f; float s = 0; for (int k = 0; k < 6; ++k) { auto& q = d[(size_t) k]; const float v = q[pi[k]]; lp[k] += (v - lp[k]) * 0.38f; q[pi[k]] = in + lp[k] * 0.80f; if (++pi[k] >= q.size()) pi[k] = 0; s += v; }
            for (int k = 0; k < 3; ++k) { auto& q = a[(size_t) k]; const float v = q[qi[k]], w = s + v * 0.5f; q[qi[k]] = w; s = v - w * 0.5f; if (++qi[k] >= q.size()) qi[k] = 0; } hp += (s - hp) * 0.02f; if (pass) out[i] = s - hp;
        }
        (c ? b.R : b.L).swap (c ? b.R : b.L); if (c == 0) d.clear(); static thread_local std::vector<float> keep; if (c == 0) { keep = out; } else { for (size_t i = 0; i < N; ++i) { b.L[i] += keep[i] * wet; b.R[i] += out[i] * wet; } }
    }
}
inline std::shared_ptr<Find> makeFind (const Spec& spec, double rate, const std::atomic<bool>* stop = nullptr)
{
    auto f = std::make_shared<Find>(); f->spec = spec; f->score = compose (spec); f->sr = rate; const float sr = (float) rate, beat = 60.0f / f->score.bpm * sr; f->len = (int) (beat * 4 * (float) spec.bars); Buf b; b.loop = f->len; b.L.assign ((size_t) f->len, 0.0f); b.R = b.L; Rng r ((uint64_t) spec.seed * 13 + (uint64_t) spec.source);
    const int src = spec.source; float prev = 0; int k = 0; const float vs = r.in (0.8f, 2.4f); auto sorted = f->score.notes; std::stable_sort (sorted.begin(), sorted.end(), [] (const Note& a, const Note& c) { return a.part != c.part ? a.part < c.part : a.t < c.t; });
    for (auto& n : sorted)
    {
        if (stop != nullptr && stop->load()) return nullptr;
        const int at = (int) (n.t * beat) % f->len, len = std::max (64, (int) (n.len * beat)); const float pan = n.part == 1 ? 0.08f : n.part == 2 ? 0.0f : ((float) (k % 4) - 1.5f) * 0.42f; ++k;
        switch (src)
        {
            case sChoir:   if (n.part == 1) { sing (b, sr, at, len, n.pitch, prev > 0 && std::abs (prev - n.pitch) < 8 ? prev : n.pitch, n.vel, 2, 0.1f, 0.25f, 1.6f + r.in (0, 0.7f), 2.1f, 0.03f, r, 0.55f, 0.07f, 0.45f); prev = n.pitch; } else sing (b, sr, at, len, n.pitch, n.pitch, n.vel, n.part == 2 ? 3 : 4, pan, 0.4f, vs * 0.6f, vs, 0.05f, r, n.part == 2 ? 0.75f : 0.62f, 0.16f, 0.7f); break;
            case sStrings: bow (b, sr, at, len, n.pitch, n.vel, n.part == 1 ? 3 : n.part == 2 ? 3 : 4, n.part == 1 ? -0.25f : n.part == 2 ? 0.35f : pan, r, n.part == 1 ? 0.52f : n.part == 2 ? 0.6f : 0.34f, n.len < 0.5f); break;
            case sPiano:   hammer (b, sr, at, len, n.pitch, n.vel, r, n.part == 1 ? 0.62f : 0.5f); break;
            case sBox:     comb (b, sr, at, n.pitch, n.vel, r, n.part == 1 ? 0.40f : 0.26f); break;
            case sOrgan:   reed (b, sr, at, len, n.pitch, n.vel, r, n.part == 1 ? 0.30f : n.part == 2 ? 0.30f : 0.19f); break;
            default:       if (n.part == 1) { const float v0 = r.in (0.6f, 3.6f), v1 = std::clamp (v0 + r.in (-1.4f, 1.4f), 0.4f, 3.8f); sing (b, sr, at, len, n.pitch, prev > 0 && std::abs (prev - n.pitch) < 9 ? prev : n.pitch - 1, n.vel, 1, 0.0f, 0.0f, v0, v1, 0.06f, r, 1.1f, 0.035f, 0.22f); sing (b, sr, at + (int) (0.018f * sr), len, n.pitch, n.pitch, n.vel, 2, 0.0f, 0.9f, v0, v1, 0.04f, r, 0.32f, 0.05f, 0.3f); prev = n.pitch; } else sing (b, sr, at, len, n.pitch, n.pitch, n.vel, 2, pan, 0.4f, 0.0f, 0.4f, 0.06f, r, 0.34f, 0.25f, 0.8f); break;
        }
    }
    static const float wet[kSources] { 1.1f, 0.8f, 0.55f, 0.75f, 0.8f, 0.7f }; smallRoom (b, sr, wet[src]);
    // level: the loud second decides, never the click
    double best = 1e-9; const int w = (int) sr; for (int i = 0; i + w <= f->len; i += w / 2) { double s = 0; for (int j = 0; j < w; ++j) s += b.L[(size_t) (i + j)] * b.L[(size_t) (i + j)] + b.R[(size_t) (i + j)] * b.R[(size_t) (i + j)]; best = std::max (best, s / (2.0 * w)); }
    float g = 0.16f / (float) std::sqrt (best), pk = 0; for (int i = 0; i < f->len; ++i) pk = std::max ({ pk, std::abs (b.L[(size_t) i]), std::abs (b.R[(size_t) i]) }); g = std::min (g, 0.92f / std::max (pk, 1e-6f));
    for (auto* v : { &b.L, &b.R }) for (auto& x : *v) x *= g;
    float mx = 0; for (int c = 0; c < 256; ++c) { double s = 0; const int a = (int) ((int64_t) c * f->len / 256), z = (int) ((int64_t) (c + 1) * f->len / 256); for (int i = a; i < z; ++i) s += b.L[(size_t) i] * b.L[(size_t) i] + b.R[(size_t) i] * b.R[(size_t) i]; f->shape[(size_t) c] = (float) std::sqrt (s / std::max (1, z - a)); mx = std::max (mx, f->shape[(size_t) c]); }
    for (auto& v : f->shape) v /= std::max (mx, 1e-9f);
    f->L.swap (b.L); f->R.swap (b.R); f->L.push_back (f->L[0]); f->R.push_back (f->R[0]); return f;
}
} // namespace archive
