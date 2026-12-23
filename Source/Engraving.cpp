#include "Engraving.h"
namespace archive
{
using P = juce::Point<float>; using F = std::vector<float>;
namespace
{
struct Tendril { std::vector<P> q; F a; float w = 0; int kind = 0; float born = 0, life = 0.1f; };
/** rolls up like a fern: the radius shrinks towards the end */
Tendril curl (P p, float th, float L, float c, float eps) { Tendril t; const int n = 90; t.q.reserve (90); for (int i = 0; i < n; ++i) { const float s = (float) i / (n - 1), a = th + c * std::log ((1 + eps) / (1 - s + eps)); t.a.push_back (a); t.q.push_back (p); p += P (std::cos (a), std::sin (a)) * (L / (n - 1)); } return t; }
struct Bed
{
    std::vector<juce::uint8> occ, reg; std::vector<Tendril> t; Bed() : occ ((size_t) (Plant::W * Plant::H), 0), reg (occ) {}
    static size_t at (int x, int y) { return (size_t) (y * Plant::W + x); }
    void disc (float x, float y, float r) { for (int j = (int) (y - r); j <= (int) (y + r); ++j) for (int i = (int) (x - r); i <= (int) (x + r); ++i) if (i >= 0 && j >= 0 && i < Plant::W && j < Plant::H && ((float) i - x) * ((float) i - x) + ((float) j - y) * ((float) j - y) <= r * r) occ[at (i, j)] = 1; }
    void add (Tendril x) { const float r = juce::jmax (0.6f, x.w * 0.95f + 0.6f); for (auto& p : x.q) disc (p.x, p.y, r); t.push_back (std::move (x)); }
    bool free (const Tendril& x, float lim) const { int hit = 0, in = 0, n = 0; for (size_t i = 16; i < x.q.size(); ++i) { const int a = juce::roundToInt (x.q[i].x), b = juce::roundToInt (x.q[i].y); if (a < 3 || b < 3 || a > Plant::W - 4 || b > Plant::H - 4) return false; hit += occ[at (a, b)]; in += reg[at (a, b)]; ++n; } return (float) hit < lim * (float) n && (float) in > 0.97f * (float) n; }
};
void blur (F& v, int w, int h, float sigma)
{
    const int r = juce::jmax (1, juce::roundToInt (sigma * 0.95f)); F o (v.size());
    for (int pass = 0; pass < 3; ++pass)
    {
        for (int y = 0; y < h; ++y) { const float* s = v.data() + y * w; float* d = o.data() + y * w; float a = s[0] * (float) r; for (int x = 0; x < r; ++x) a += s[juce::jmin (w - 1, x)]; for (int x = 0; x < w; ++x) { a += s[juce::jmin (w - 1, x + r)]; d[x] = a / (float) (2 * r + 1); a -= s[juce::jmax (0, x - r)]; } }
        F col ((size_t) w); for (int x = 0; x < w; ++x) { col[(size_t) x] = o[(size_t) x] * (float) r; } for (int y = 0; y < r; ++y) for (int x = 0; x < w; ++x) col[(size_t) x] += o[(size_t) (juce::jmin (h - 1, y) * w + x)];
        for (int y = 0; y < h; ++y) { const float* in = o.data() + juce::jmin (h - 1, y + r) * w; const float* out = o.data() + juce::jmax (0, y - r) * w; float* d = v.data() + y * w; for (int x = 0; x < w; ++x) { col[(size_t) x] += in[x]; d[x] = col[(size_t) x] / (float) (2 * r + 1); col[(size_t) x] -= out[x]; } }
    }
}
F noise (float sigma, Rng& r) { F v ((size_t) (Plant::pw * Plant::ph)); for (auto& x : v) x = r.f() - 0.5f; if (sigma > 0.5f) blur (v, Plant::pw, Plant::ph, sigma); double m = 0, s = 0; for (auto x : v) m += x; m /= (double) v.size(); for (auto x : v) s += (x - m) * (x - m); const float k = 1 / (float) std::sqrt (s / (double) v.size() + 1e-12); for (auto& x : v) x = (x - (float) m) * k; return v; }
inline float gauss (float x, float w) { x /= w; x *= x; return x > 9 ? 0.0f : std::exp (-x); }
struct Flower { float x, y, r; };
void flower (juce::Path& p, const Flower& f, float k) { for (int i = 0; i < 6; ++i) { const float a = f.x + (float) i * kTau / 6, ux = std::cos (a), uy = std::sin (a); auto q = [&] (float u, float v) { return P (f.x + f.r * k * (ux * u - uy * v), f.y + f.r * k * (uy * u + ux * v)); }; p.startNewSubPath (q (.16f, 0)); p.cubicTo (q (.35f, .42f), q (.85f, .46f), q (1, .06f)); p.cubicTo (q (.95f, 0), q (.95f, 0), q (1, -.06f)); p.cubicTo (q (.85f, -.46f), q (.35f, -.42f), q (.16f, 0)); p.closeSubPath(); } }
void body (juce::Path& p, const Tendril& t, float extra)
{
    const int n = (int) t.q.size(); auto w = [&] (int i) { const float s = (float) i / (float) (n - 1); return extra + 0.5f * t.w * (t.kind == 2 ? std::pow (juce::jmax (0.0f, std::sin (kPi * juce::jlimit (0.0f, 1.0f, s))), 0.35f) : t.kind == 1 ? std::pow (juce::jmax (0.0f, std::sin (kPi * juce::jmin (1.0f, s * .93f + .07f))), 0.7f) : .28f + .72f * std::pow (1 - s, .8f)); };
    for (int i = 0; i < n; ++i) { const P q (t.q[(size_t) i].x - std::sin (t.a[(size_t) i]) * w (i), t.q[(size_t) i].y + std::cos (t.a[(size_t) i]) * w (i)); i ? p.lineTo (q) : p.startNewSubPath (q); } for (int i = n; --i >= 0;) p.lineTo (t.q[(size_t) i].x + std::sin (t.a[(size_t) i]) * w (i), t.q[(size_t) i].y - std::cos (t.a[(size_t) i]) * w (i)); p.closeSubPath(); if (t.kind == 0) { const float r = t.w * .42f + extra; p.addEllipse (t.q.back().x - r, t.q.back().y - r, r * 2, r * 2); }
}
}
std::shared_ptr<Plant> Plant::grow (const Find& f, juce::Thread* th)
{
    auto out = std::make_shared<Plant>(); out->seed = f.spec.seed; out->source = f.spec.source; out->shape = f.shape; auto gone = [th] { return th != nullptr && th->threadShouldExit(); };
    // the outline: how loud the find is, wide enough to live in
    F env ((size_t) W, 0.0f); for (int x = X0; x < X1; ++x) { const float u = (float) (x - X0) / (X1 - X0) * 255; const int i = juce::jmin (254, (int) u); const float v = f.shape[(size_t) i] + (f.shape[(size_t) i + 1] - f.shape[(size_t) i]) * (u - (float) i), e = juce::jmin (1.0f, juce::jmin ((float) (x - X0) / 60 + 0.12f, (float) (X1 - x) / 80 + 0.08f)); env[(size_t) x] = std::pow (v, 1.3f) * e; }
    { F e2 = env; blur (e2, W, 1, 15); float lo = 9, hi = 0; for (int x = X0 + 90; x < X1 - 100; ++x) { lo = juce::jmin (lo, e2[(size_t) x]); hi = juce::jmax (hi, e2[(size_t) x]); } const float k = 1 / juce::jmax (0.08f, hi - lo); for (int x = 0; x < W; ++x) { const float e = juce::jmin (1.0f, juce::jmin ((float) (x - X0) / 90 + 0.10f, (float) (X1 - x) / 110 + 0.06f)); env[(size_t) x] = x < X0 || x >= X1 ? 0.0f : (0.52f + 0.48f * juce::jlimit (0.0f, 1.0f, (e2[(size_t) x] - lo) * k)) * e * 176; } blur (env, W, 1, 6); }
    const float yc = 202; Rng r0 ((uint64_t) f.spec.seed * 7 + (uint64_t) f.spec.source * 131 + 5); const float f1 = r0.in (7.4f, 10.8f), p1 = r0.in (0, kTau), am = r0.in (26, 38);
    Tendril stem; stem.kind = 2; stem.w = 8.4f; for (int i = 0; i < 700; ++i) { const float s = (float) i / 699; stem.q.push_back ({ X0 + (X1 - X0) * s, yc + am * std::sin (s * f1 + p1) * std::sqrt (juce::jmax (0.0f, std::sin (kPi * s))) }); } for (int i = 0; i < 700; ++i) { const auto d = stem.q[(size_t) juce::jmin (699, i + 1)] - stem.q[(size_t) juce::jmax (0, i - 1)]; stem.a.push_back (std::atan2 (d.y, d.x)); } stem.life = 0.72f;
    std::vector<Flower> fl; for (int k = 0; k < 5; ++k) { const float x = X0 + (X1 - X0) * (0.13f + 0.185f * (float) k + r0.in (-.035f, .035f)), sg = r0.chance (.5f) ? 1.0f : -1.0f; fl.push_back ({ x, stem.q[(size_t) ((x - X0) / (X1 - X0) * 699)].y + sg * env[(size_t) x] * r0.in (.44f, .58f), r0.in (19, 27) }); }
    Bed ground; for (int x = X0; x < X1; ++x) { const float cy = 0.5f * (yc + stem.q[(size_t) ((x - X0) * 699 / (X1 - X0))].y); for (int y = juce::jmax (0, (int) (cy - env[(size_t) x])); y < juce::jmin (H, (int) (cy + env[(size_t) x])); ++y) ground.reg[Bed::at (x, y)] = 1; }
    // several plants, the fullest one stays
    Bed best; float bestV = -1;
    for (int k = 0; k < 6 && ! gone(); ++k)
    {
        Bed b = ground; Rng r ((uint64_t) f.spec.seed * 977 + (uint64_t) (k * 31 + f.spec.source)); for (auto& q : fl) b.disc (q.x, q.y, q.r + 3); b.add (stem); const int tries = 9000;
        for (int i = 0; i < tries; ++i)
        {
            const float L = 285 * std::pow (17.0f / 285, (float) i / (float) tries) * r.in (.8f, 1.15f); const size_t pi = r.chance (.32f) ? 0 : (size_t) r.n ((int) b.t.size()); if (b.t[pi].w < L * .025f) continue; const int n = (int) b.t[pi].q.size(), j = (int) (r.in (.05f, pi == 0 ? .95f : .72f) * (float) (n - 1)); const float sd = r.chance (.5f) ? 1.0f : -1.0f;
            auto c = curl (b.t[pi].q[(size_t) j], b.t[pi].a[(size_t) j] + sd * r.in (.25f, .75f), L, sd * r.in (1.5f, 2.3f), r.in (.035f, .09f)); c.w = juce::jmin (b.t[pi].w * .9f, L * .05f); if (! b.free (c, .05f)) continue;
            c.born = b.t[pi].born + b.t[pi].life * (float) j / (float) (n - 1); c.life = .04f + L / 1500; const auto parent = c; b.add (c);
            if (L > 46) for (int m = 1; m < 2 + (int) (L / 42); ++m) { const int i2 = (int) ((.04f + .085f * (float) m) * 89); if (i2 > 80) break; auto l = curl (parent.q[(size_t) i2], parent.a[(size_t) i2] - sd * (.10f + .05f * (float) m), L * (.62f - .06f * (float) m), sd * r.in (.45f, .8f), .12f); l.w = parent.w * .62f; l.kind = 1; l.born = parent.born + parent.life * (float) i2 / 89; l.life = parent.life * .7f; if (L * (.62f - .06f * (float) m) > 12 && b.free (l, .55f)) b.add (l); }
        }
        float lo = 1, sum = 0; for (int s = 0; s < 8; ++s) for (int sg = 0; sg < 2; ++sg) { int a = 0, n = 0; for (int x = X0 + (X1 - X0) * s / 8; x < X0 + (X1 - X0) * (s + 1) / 8; x += 2) for (int y = sg ? (int) yc : 0; y < (sg ? H : (int) yc); y += 2) if (b.reg[Bed::at (x, y)]) { ++n; a += b.occ[Bed::at (x, y)]; } const float v = n > 40 ? (float) a / (float) n : .3f; lo = juce::jmin (lo, v); sum += v / 16; }
        if (const float v = sum + 1.1f * lo; v > bestV) { bestV = v; best = std::move (b); }
    }
    if (gone()) return nullptr;
    // draw: the metal, the cuts in it, and when each part appeared
    const juce::SoftwareImageType soft; juce::Image im (juce::Image::SingleChannel, pw, ph, true, soft), cut (juce::Image::SingleChannel, pw, ph, true, soft), bi (juce::Image::ARGB, pw, ph, true, soft); float last = .01f; for (auto& t : best.t) last = juce::jmax (last, t.born + t.life);
    {
        juce::Graphics g (im), c (cut), b (bi); for (auto* x : { &g, &c, &b }) x->addTransform (juce::AffineTransform::scale (S)); g.setColour (juce::Colours::white); c.setColour (juce::Colours::white);
        for (auto& t : best.t)
        {
            juce::Path p; body (p, t, 0); g.fillPath (p); const int n = (int) t.q.size(), step = t.kind == 2 ? 14 : 15;
            for (int i = 0; i < n - 1; i += step) { juce::Path s; s.startNewSubPath (t.q[(size_t) i]); for (int k = i + 1; k <= juce::jmin (n - 1, i + step); ++k) s.lineTo (t.q[(size_t) k]); const float v = juce::jlimit (0.0f, 1.0f, (t.born + t.life * (float) i / (float) n) / last); b.setColour (juce::Colour::fromFloatRGBA (v, v, v, 1)); b.strokePath (s, juce::PathStrokeType (t.w + 5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            if (t.w > 2.6f) for (float o : { -.22f, .2f }) { juce::Path v; for (int i = 3; i < n * 4 / 5; ++i) { const float d = o * t.w * (1 - (float) i / (float) n); const P q (t.q[(size_t) i].x - std::sin (t.a[(size_t) i]) * d, t.q[(size_t) i].y + std::cos (t.a[(size_t) i]) * d); i == 3 ? v.startNewSubPath (q) : v.lineTo (q); } c.strokePath (v, juce::PathStrokeType (.6f)); }
        }
        for (auto& q : fl) { juce::Path p; flower (p, q, 1); g.fillPath (p); const float v = juce::jlimit (0.0f, 1.0f, (q.x - X0) / (X1 - X0) * .72f / last + .16f); b.setColour (juce::Colour::fromFloatRGBA (v, v, v, 1)); b.fillEllipse (q.x - q.r - 2, q.y - q.r - 2, q.r * 2 + 4, q.r * 2 + 4); for (int i = 0; i < 6; ++i) { const float a = q.x + (float) i * kTau / 6; for (float o : { -.17f, 0.0f, .17f }) c.drawLine (q.x + q.r * (std::cos (a) * .3f), q.y + q.r * std::sin (a) * .3f, q.x + q.r * (std::cos (a) * .72f - std::sin (a) * o), q.y + q.r * (std::sin (a) * .72f + std::cos (a) * o), .6f); } c.drawEllipse (q.x - q.r * .17f, q.y - q.r * .17f, q.r * .34f, q.r * .34f, .6f); }
    }
    const size_t N = (size_t) (pw * ph); F mk (N), vn (N); out->birth.resize (N); { juce::Image::BitmapData a (im, juce::Image::BitmapData::readOnly), c (cut, juce::Image::BitmapData::readOnly), b (bi, juce::Image::BitmapData::readOnly); for (int y = 0; y < ph; ++y) for (int x = 0; x < pw; ++x) { const size_t i = (size_t) (y * pw + x); mk[i] = (float) *a.getPixelPointer (x, y) / 255; vn[i] = (float) *c.getPixelPointer (x, y) / 255; out->birth[i] = ((const juce::PixelARGB*) b.getPixelPointer (x, y))->getGreen(); } }
    if (gone()) return nullptr;
    // height: rounded wire on hammered ground
    const float R = 3.4f * S; F d (N); for (size_t i = 0; i < N; ++i) d[i] = mk[i] > .5f ? 1e6f : 0; auto rel = [&d] (size_t i, size_t j, float c) { if (d[j] + c < d[i]) d[i] = d[j] + c; };
    for (int y = 1; y < ph - 1; ++y) for (int x = 1; x < pw - 1; ++x) { const size_t i = (size_t) (y * pw + x); if (d[i] > 0) { rel (i, i - 1, 1); rel (i, i - (size_t) pw, 1); rel (i, i - (size_t) pw - 1, 1.4142f); rel (i, i - (size_t) pw + 1, 1.4142f); } } for (int y = ph - 2; y > 0; --y) for (int x = pw - 2; x > 0; --x) { const size_t i = (size_t) (y * pw + x); if (d[i] > 0) { rel (i, i + 1, 1); rel (i, i + (size_t) pw, 1); rel (i, i + (size_t) pw + 1, 1.4142f); rel (i, i + (size_t) pw - 1, 1.4142f); } }
    Rng rn (11); const F c1 = noise (2.25f, rn), c2 = noise (1.1f, rn); F ins (N); for (int y = 0; y < ph; ++y) for (int x = 0; x < pw; ++x) ins[(size_t) (y * pw + x)] = ground.reg[Bed::at (juce::jmin (W - 1, (int) ((float) x / S)), juce::jmin (H - 1, (int) ((float) y / S)))]; blur (ins, pw, ph, 15 * S); F sh = mk; blur (sh, pw, ph, 2.5f * S); F h (N);
    for (size_t i = 0; i < N; ++i) { ins[i] = smooth01 (.25f, .95f, ins[i]); const float t = juce::jlimit (0.0f, 1.0f, d[i] / R); h[i] = (std::sqrt (juce::jmax (0.0f, 1 - (1 - t) * (1 - t))) * R - vn[i] * mk[i] * 2.4f * S * .5f + (c1[i] + .5f * c2[i]) * .64f * ins[i] * (1 - mk[i])); } blur (h, pw, ph, .55f);
    if (gone()) return nullptr;
    { const F n1 = noise (17, rn), n2 = noise (3.6f, rn), n3 = noise (1.2f, rn); out->grain.resize (N); for (size_t i = 0; i < N; ++i) out->grain[i] = (juce::uint8) juce::jlimit (0.0f, 255.0f, 255 * (.5f + .20f * n1[i] + .12f * n2[i] + .09f * n3[i]) * .8f + 25); }
    out->metal.resize (N); for (auto& s : out->side) for (auto* v : { &s.a, &s.b, &s.field, &s.fieldA, &s.shade }) v->assign (N, 0); auto b8 = [] (float v) { return (juce::uint8) juce::jlimit (0.0f, 255.0f, v * 255); }; const int ox = (int) (2 * S), oy = (int) (2.5f * S);
    for (int y = 1; y < ph - 1; ++y)
    {
        if (gone()) return nullptr;
        for (int x = 1; x < pw - 1; ++x)
        {
            const size_t i = (size_t) (y * pw + x), up = i - (size_t) pw, dn = i + (size_t) pw; const float m = mk[i]; out->metal[i] = b8 (m); if (m < .004f && ins[i] < .004f && sh[i] < .004f) continue;
            const float gx = (h[up + 1] + 2 * h[i + 1] + h[dn + 1] - h[up - 1] - 2 * h[i - 1] - h[dn - 1]) * .125f, gy = (h[dn - 1] + 2 * h[dn] + h[dn + 1] - h[up - 1] - 2 * h[up] - h[up + 1]) * .125f, k = 1 / std::sqrt (1 + gx * gx + gy * gy), nx = -gx * k, ny = -gy * k;
            const float shd = x > ox && y > oy ? juce::jlimit (0.0f, 1.0f, sh[i - (size_t) ox - (size_t) (oy * pw)] - m) : 0.0f;
            for (int l = 0; l < 2; ++l)
            {
                const float lx = l ? .5f : -.5f, ly = -.8f, t = nx * lx + ny * ly, u = nx * -ly + ny * lx, e = gauss (t - .55f, .195f) + .8f * gauss (t - .86f, .07f) + .34f * gauss (t + .62f, .13f) + .35f * gauss (u - .7f, .1f) + .10f * juce::jlimit (0.0f, 1.0f, t);
                const float lum = .72f + .65f * gauss ((float) x / S - 520, 480); const float night = lum * (.13f + .34f * juce::jlimit (0.0f, 1.0f, t)) + e * lum * 1.6f + .03f, dayv = juce::jlimit (0.0f, 1.2f, .54f + .46f * juce::jlimit (-.95f, .9f, t) + .3f * e);
                (l ? out->side[0].b : out->side[0].a)[i] = b8 (night); (l ? out->side[1].b : out->side[1].a)[i] = b8 (dayv * (m > .04f && m < .96f ? .62f : 1.0f));
                if (l == 0) { const float fd = ins[i] * (1 - m); out->side[0].field[i] = out->side[0].fieldA[i] = b8 (e * lum * fd * .36f); const float v = .20f * juce::jlimit (-1.0f, .5f, t) * fd; out->side[1].fieldA[i] = b8 (std::abs (v) * 1.15f); out->side[1].field[i] = v > 0 ? out->side[1].fieldA[i] : 0; }
            }
            const float rim = juce::jlimit (0.0f, 1.0f, juce::jmax (mk[i - 1], mk[i + 1], juce::jmax (mk[up], mk[dn])) - m); out->side[0].shade[i] = b8 (.5f * shd); out->side[1].shade[i] = b8 (1 - (1 - .5f * shd) * (1 - .5f * rim));
        }
    }
    for (int i = 0; i < 700; i += 7) out->stem.push_back (stem.q[(size_t) i] + P (0, Top)); return out;
}

juce::Rectangle<int> Engraving::update (float d, float gr, float li, float gl, bool dy)
{
    if (plant == nullptr) return {}; if (! img.isValid()) { img = juce::Image (juce::Image::ARGB, Plant::pw, Plant::ph, true, juce::SoftwareImageType()); dirty = true; }
    const bool all = dirty || std::abs (d - decay) > .0004f || std::abs (gr - grown) > .0004f || dy != day; decay = d; grown = gr; day = dy; light = li; glow = gl; dirty = false; const int span = 190;
    int a = Plant::pw, b = 0; if (li >= 0) { const float x = Plant::X0 + (Plant::X1 - Plant::X0) * li; a = juce::jlimit (0, Plant::pw, (int) ((x - span) * Plant::S)); b = juce::jlimit (0, Plant::pw, (int) ((x + span) * Plant::S)); }
    int x0 = 0, x1 = Plant::pw; if (! all) { x0 = juce::jmin (a, lit1 > lit0 ? lit0 : a); x1 = juce::jmax (b, lit1); if (x1 <= x0) return {}; } lit0 = a; lit1 = b; if (b <= a) lit0 = lit1 = 0;
    if (! all && li >= 0 && x1 - x0 > Plant::pw / 2 && b - a < Plant::pw / 3) { x0 = 0; x1 = Plant::pw; }
    columns (x0, x1); return juce::Rectangle<float> ((float) x0 / Plant::S, Plant::Top, (float) (x1 - x0) / Plant::S, Plant::H).getSmallestIntegerContainer();
}
void Engraving::columns (int x0, int x1)
{
    const auto& s = plant->side[day ? 1 : 0]; juce::Image::BitmapData im (img, juce::Image::BitmapData::readWrite); const int n = x1 - x0; if (n <= 0) return;
    struct Col { int cut, turn, add; }; std::vector<Col> col ((size_t) n);
    for (int i = 0; i < n; ++i) { const float x = (float) (x0 + i) / Plant::S, u = (x - Plant::X0) / (Plant::X1 - Plant::X0); auto& c = col[(size_t) i]; c.cut = (int) (((eaten (decay, u) * 1.25f - .06f) * .8f) * 255 + 25); c.turn = 0; c.add = 0; if (light >= 0) { const float dx = x - (Plant::X0 + (Plant::X1 - Plant::X0) * light); const float w = gauss (dx, 95); c.turn = (int) (256 * juce::jmin (1.0f, w * 1.2f) * smooth01 (-30, 30, dx)); c.add = (int) ((day ? 80 : 190) * w * (.25f + .75f * glow)); } }
    // tables: whole/eaten, bright broken edges, growth, colour
    int keep[512], edge[512], up[256]; for (int i = 0; i < 512; ++i) { const float k = smooth01 (-10, 10, (float) (i - 256)); keep[i] = (int) (k * 256); edge[i] = (int) (4 * k * (1 - k) * (day ? -40 : 70)); } for (int i = 0; i < 256; ++i) up[i] = grown >= 1 ? 256 : (int) (256 * juce::jlimit (0.0f, 1.0f, (grown * 1.08f - (float) i / 255) * 22));
    juce::uint8 lr[256], lg[256], lb[256]; for (int i = 0; i < 256; ++i) { const float v = (float) i / 255; lr[i] = (juce::uint8) (255 * (day ? .055f + .91f * v : .004f + .926f * v)); lg[i] = (juce::uint8) (255 * (day ? .055f + .917f * v : .006f + .944f * v)); lb[i] = (juce::uint8) (255 * (day ? .085f + .90f * v : .013f + .987f * v)); }
    for (int y = 0; y < Plant::ph; ++y)
    {
        auto* px = (juce::PixelARGB*) im.getPixelPointer (x0, y); const size_t row = (size_t) (y * Plant::pw + x0); const auto *me = plant->metal.data() + row, *gn = plant->grain.data() + row, *bt = plant->birth.data() + row, *a = s.a.data() + row, *b = s.b.data() + row, *f = s.field.data() + row, *fa = s.fieldA.data() + row, *sd = s.shade.data() + row;
        for (int i = 0; i < n; ++i)
        {
            if ((me[i] | fa[i] | sd[i]) == 0) { px[i] = juce::PixelARGB (0, 0, 0, 0); continue; } const auto& c = col[(size_t) i]; const int q = juce::jlimit (0, 511, (int) gn[i] - c.cut + 256), k = (keep[q] * up[bt[i]]) >> 8, m = (me[i] * k) >> 8, sh = (sd[i] * k) >> 8;
            const int fk = 140 + ((116 * keep[q]) >> 8), fA = (fa[i] * fk) >> 8, fC = (f[i] * fk) >> 8, A1 = fA + ((sh * (255 - fA)) >> 8); int v = a[i] + (((b[i] - a[i]) * c.turn) >> 8) + edge[q]; v += (v * c.add) >> 8; v = v < 0 ? 0 : v > 255 ? 255 : v; const int im1 = 255 - m, A = m + ((A1 * im1 + 127) / 255); const int fl = (fC * im1) >> 8; auto mix = [m, fl, A] (int col_) { return (juce::uint8) juce::jmin (A, ((col_ * m + 127) / 255) + fl); }; px[i] = juce::PixelARGB ((juce::uint8) A, mix (lr[v]), mix (lg[v]), mix (lb[v]));
        }
    }
}
} // namespace archive
