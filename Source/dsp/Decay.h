#pragma once
// Time. Seven ways a recording ages, all driven by one number; how far each goes is up to its knob.
#include "Find.h"
namespace archive
{
inline float smooth01 (float a, float b, float x) { const float t = std::clamp ((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }
/** how much time has eaten at place u (0..1) of the find: the end goes first. The picture and the sound use the same curve. */
inline float eaten (float decay, float u) { return std::min (1.25f, decay * 1.75f * std::pow (smooth01 (-0.02f, 1.1f, u), 1.5f) + decay * 0.16f + 0.62f * decay * decay * decay * decay); }

struct Svf { float g = 0, k = 1, a = 0, z1 = 0, z2 = 0, lp = 0, hp = 0; void set (float f, float q, float sr) { g = std::tan (kPi * std::min (f, sr * 0.45f) / sr); k = 1 / q; a = 1 / (1 + g * (g + k)); } void run (float x) { hp = (x - (g + k) * z1 - z2) * a; const float b = g * hp + z1; z1 = b + g * hp; lp = g * b + z2; z2 = lp + g * b; } };
struct Ages { float decay = 0, tape = 0, copies = 0, dust = 0, gaps = 0, bleach = 0, warp = 0, room = 0, mix = 1; };
class Decay
{
public:
    void prepare (double rate) { sr = (float) rate; for (auto& d : line) d.assign (16384, 0.0f); for (auto& s : past) s.assign ((size_t) (sr * 0.5f) + 8, 0.0f); static const int len[8] { 1559, 1877, 2129, 2467, 2819, 3181, 3559, 3907 }; for (int i = 0; i < 8; ++i) fdn[i].assign ((size_t) ((float) len[i] * sr / 48000.0f * 1.5f) + 4, 0.0f); reset(); }
    void reset() { for (auto& d : line) std::fill (d.begin(), d.end(), 0.0f); for (auto& s : past) std::fill (s.begin(), s.end(), 0.0f); for (auto& f : fdn) std::fill (f.begin(), f.end(), 0.0f); for (auto& f : hp) f = {}; for (auto& f : lp) f = {}; for (auto& f : hump) f = {}; for (int i = 0; i < 8; ++i) { fi[i] = 0; fl[i] = 0; } for (auto& v : tl) v = 0; for (auto& v : sh) v = 0; gate = age = 0; gapG = 1; gapLeft = 0; ck[0] = ck[1] = 0; }
    std::atomic<float> gapNow { 0 };
    /** place: where in the find the loudest voice is; on: whether anything plays */
    void process (float* L, float* R, int n, const Ages& p, float place, bool on)
    {
        for (int i0 = 0; i0 < n; i0 += 32)
        {
            const int m = std::min (32, n - i0); const float want = std::min (1.0f, 0.45f * p.decay + 0.62f * eaten (p.decay, place)); age += (want - age) * (1 - std::exp (-(float) m / (0.06f * sr)));
            auto sq = [this] (float k) { return k * age; }; const float tp = sq (p.tape), cp = sq (p.copies), du = sq (p.dust), gp = sq (p.gaps), bl = sq (p.bleach), wp = sq (p.warp), rm = p.room * (0.18f + 0.82f * age);
            // slow and fast wrongness of the motor
            const float dt = (float) m / sr; w1 = std::fmod (w1 + dt * 0.47f, 1.0f); w2 = std::fmod (w2 + dt * 0.19f, 1.0f); w3 = std::fmod (w3 + dt * 6.3f, 1.0f); wr += (r.in (-1, 1) - wr) * 0.02f; const float dep = wp * wp * 0.0062f * sr; const float dTo = 2 + dep * (1.35f + 0.75f * std::sin (w1 * kTau) + 0.45f * std::sin (w2 * kTau) + wr * 1.1f) + wp * 0.00016f * sr * (1 + std::sin (w3 * kTau)), dStep = (dTo - dly) / (float) m;
            const float drive = 1 + 5.5f * tp * tp + 1.2f * tp, inv = 1 / std::pow (drive, 0.72f), hf = 1 - std::exp (-kTau * 19000.0f * std::exp (-1.9f * tp) / sr); for (int c = 0; c < 2; ++c) { hump[c].set (85, 0.9f, sr); hp[c].set (18 + 430 * bl * bl + 60 * bl, 0.72f + 0.5f * bl, sr); lp[c].set (20000 * std::exp (-3.5f * bl), 0.72f + 0.75f * bl * bl, sr); }
            const float hold = 1 + (sr / 48000.0f) * 5.2f * cp * cp + 0.6f * cp * (cp > 0.02f), bits = std::exp2 (15.0f - 9.2f * std::pow (cp, 0.7f)), crush = std::min (1.0f, cp * 5), lpc = 1 - std::exp (-kTau * std::min (0.45f * sr, 0.62f * sr / hold) / sr);
            gate += ((on ? 1.0f : 0.0f) - gate) * (1 - std::exp (-(float) m / ((on ? 0.03f : 0.7f) * sr))); const float hiss = du > 0.001f ? 0.0009f * std::exp (2.9f * du) * std::min (1.0f, du * 12) : 0.0f, pop = (0.6f + 26 * du * du) / sr * (du > 0.004f ? 1.0f : 0.0f);
            const float even = 1 - 0.40f * age; const float rt = 0.70f + 0.255f * rm, damp = 0.62f - 0.40f * age, wet = 0.95f * rm * rm + 0.12f * rm;
            for (int i = 0; i < m; ++i)
            {
                const int a = i0 + i; const float dry[2] { L[a], R[a] }; float x[2] { L[a], R[a] }; dly += dStep;
                // a hole in the tape, or a groove that sticks
                if (gapLeft <= 0) { if (on && r.f() < gp * gp * 5.5f / sr + gp * 0.25f / sr) { gapLen = gapLeft = (int) (sr * r.in (0.03f, 0.07f + 0.30f * gp)); stick = r.chance (0.42f); stickLen = std::max (200, (int) (sr * r.in (0.025f, 0.12f))); stickAt = pw; gapTo = stick ? 1.0f : 1 - std::min (1.0f, 0.55f + 0.6f * gp); } }
                else if (--gapLeft == 0) { gapTo = 1; stick = false; }
                gapG += (gapTo - gapG) * 0.012f;
                for (int c = 0; c < 2; ++c)
                {
                    auto& pa = past[c]; pa[(size_t) pw] = x[c]; stickMix[c] += ((stick ? 1.0f : 0.0f) - stickMix[c]) * 0.02f;
                    if (stickMix[c] > 0.001f) { const int sz = (int) pa.size(), q = ((stickAt - stickLen + (gapLen - gapLeft) % stickLen) % sz + sz) % sz; x[c] += (pa[(size_t) q] - x[c]) * stickMix[c]; } x[c] *= gapG;
                    auto& d = line[c]; d[(size_t) w] = x[c]; const float rp = (float) w - dly * (c ? 1.04f : 1.0f) + 16384.0f; const int ip = (int) rp; const float fr = rp - (float) ip; const float y0 = d[(size_t) (ip - 1) & 16383], y1 = d[(size_t) ip & 16383], y2 = d[(size_t) (ip + 1) & 16383], y3 = d[(size_t) (ip + 2) & 16383]; const float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); float y = ((c3 * fr + c2) * fr + c1) * fr + y1;
                    // tape
                    hump[c].run (y); y += (y - hump[c].lp - hump[c].hp) * 0.5f * tp; { const float b = 0.12f * tp; y = (std::tanh (y * drive + b) - std::tanh (b)) * inv * (1 + 0.25f * tp) + (tp < 0.001f ? 0.0f : 0.0f); if (tp < 0.05f) y = y * (tp * 20) + x[c] * 0; } if (tp < 0.05f) { float z = ((c3 * fr + c2) * fr + c1) * fr + y1; y += z * (1 - tp * 20); }
                    tl[c] += (y - tl[c]) * hf; y += (tl[c] - y) * std::min (1.0f, tp * 8);
                    // copies of copies: fewer points, coarser steps
                    if (crush > 0.001f) { pre[c] += (y - pre[c]) * lpc; ck[c] += 1; if (ck[c] >= hold) { ck[c] -= hold; ck[c] += (r.f() - 0.5f) * 0.35f * cp; const float s = pre[c] < 0 ? -1.0f : 1.0f, mu = std::log1p (40 * std::min (1.0f, std::abs (pre[c]))) / 3.7135721f, q = std::round (mu * bits) / bits; sh[c] = s * (std::exp (q * 3.7135721f) - 1) / 40; } y += (sh[c] - y) * crush; }
                    hp[c].run (y); y = hp[c].hp; lp[c].run (y); y = lp[c].lp; if (bl < 0.02f) { const float k = bl * 50; y = y * k + preB (c, y, k); } y *= 1 + 0.55f * bl; x[c] = y;
                }
                // room: eight walls
                { float s = 0, o[8]; for (int k = 0; k < 8; ++k) { auto& q = fdn[k]; const float v = q[(size_t) fi[k]]; fl[k] += (v - fl[k]) * damp; o[k] = fl[k]; s += o[k]; } s *= 0.25f; for (int k = 0; k < 8; ++k) { auto& q = fdn[k]; q[(size_t) fi[k]] = (k & 1 ? x[1] : x[0]) * 0.34f + (o[k] - s) * rt; if (++fi[k] >= (int) q.size()) fi[k] = 0; } x[0] += (o[0] - o[2] + o[4] - o[6]) * wet; x[1] += (o[1] - o[3] + o[5] - o[7]) * wet; }
                // dust lies on top of everything
                if (hiss > 0) { const float n1 = r.f() - 0.5f, n2 = r.f() - 0.5f; h1 += (n1 - h1) * 0.35f; h2 += (n2 - h2) * 0.35f; if (r.f() < pop) { const float q = r.f(); cr += q * q * q * q * (0.05f + 0.34f * du) * (r.chance (0.5f) ? 1.0f : -1.0f); cp2 = r.in (-0.6f, 0.6f); } cv += (cr - cv) * 0.45f; cr *= 0.82f; x[0] += (h1 * hiss * 9 + cv * (1 - cp2)) * gate; x[1] += (h2 * hiss * 9 + cv * (1 + cp2)) * gate; }
                x[0] *= even; x[1] *= even; L[a] = dry[0] + (x[0] - dry[0]) * p.mix; R[a] = dry[1] + (x[1] - dry[1]) * p.mix; w = (w + 1) & 16383; if (++pw >= (int) past[0].size()) pw = 0;
            }
        }
        gapNow.store (stick ? 0.7f : 1 - gapG);
    }
private:
    float preB (int, float y, float k) { return y * (1 - k); }
    float sr = 48000, age = 0, gate = 0, dly = 2, w1 = 0, w2 = 0.3f, w3 = 0, wr = 0, tl[2] {}, sh[2] {}, pre[2] {}, ck[2] {}, h1 = 0, h2 = 0, cr = 0, cv = 0, cp2 = 0, gapG = 1, gapTo = 1, fl[8] {}, stickMix[2] {}; bool stick = false;
    int w = 0, pw = 0, gapLeft = 0, gapLen = 1, stickLen = 1000, stickAt = 0, fi[8] {}; std::vector<float> line[2], past[2], fdn[8]; Svf hp[2], lp[2], hump[2]; Rng r { 99 };
};
} // namespace archive
