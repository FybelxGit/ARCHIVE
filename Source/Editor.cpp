#include "Editor.h"
#include "ArchiveData.h"
namespace archive
{
using P = juce::Point<float>;
namespace look
{
static juce::Typeface::Ptr face (bool serif) { static juce::Typeface::Ptr a = juce::Typeface::createSystemTypefaceFor (ArchiveData::AlmendraItalic_ttf, ArchiveData::AlmendraItalic_ttfSize), b = juce::Typeface::createSystemTypefaceFor (ArchiveData::InterBold_otf, ArchiveData::InterBold_otfSize); return serif ? a : b; }
juce::Font serif (float h) { return juce::Font (juce::FontOptions (face (true))).withPointHeight (h); }
juce::Font sans (float h, float track) { return juce::Font (juce::FontOptions (face (false))).withPointHeight (h).withExtraKerningFactor (track); }
std::function<double()>& clock() { static std::function<double()> c = [] { return juce::Time::getMillisecondCounterHiRes() * 0.001; }; return c; }
static void needle (juce::Path& p, P a, P b, float w)
{
    const auto d = b - a; const float l = juce::jmax (1e-3f, d.getDistanceFromOrigin()); const P n (-d.y / l * w / 2, d.x / l * w / 2), m = a + d * .5f; p.startNewSubPath (a); p.cubicTo (a + d * .3f + n * .4f, m + n - d * .1f, m + n); p.cubicTo (m + n + d * .1f, b - d * .3f + n * .4f, b); p.cubicTo (b - d * .3f - n * .4f, m - n + d * .1f, m - n); p.cubicTo (m - n - d * .1f, a + d * .3f - n * .4f, a); p.closeSubPath();
}
void needle (juce::Graphics& g, P a, P b, float w) { juce::Path p; needle (p, a, b, w); g.fillPath (p); }
juce::Path seal (int source)
{
    static const std::vector<std::vector<std::vector<int>>> s {
#include "Seals.inc"
    };
    juce::Path p; p.setUsingNonZeroWinding (true); for (auto& q : s[(size_t) juce::jlimit (0, 5, source)]) for (float m : { 1.0f, -1.0f }) { for (size_t i = 0; i + 1 < q.size(); i += 2) { const P k (m * (float) q[i] * .001f, (float) q[i + 1] * .001f); i ? p.lineTo (k) : p.startNewSubPath (k); } p.closeSubPath(); }
    needle (p, { 0, -1.32f }, { 0, 1.32f }, .1f); return p;
}
}
static void print (juce::Graphics& g, const juce::String& t, float x, float base, const juce::Font& f, juce::Justification j = juce::Justification::centred) { g.setFont (f); const float w = 700, l = j.testFlags (juce::Justification::left) ? x : j.testFlags (juce::Justification::right) ? x - w : x - w / 2; const float a = f.getAscent(); g.drawText (t, juce::Rectangle<float> (l, base - a, w, f.getHeight() + 1), juce::Justification (j.getOnlyHorizontalFlags() | juce::Justification::top), false); }

Look::Look() { setDefaultSansSerifTypeface (look::face (true)); colours(); }
void Look::colours()
{
    const auto bg = day ? juce::Colour (0xffd9dbe0) : juce::Colour (0xff0c0d11), fg = look::ink (day); setColour (juce::PopupMenu::backgroundColourId, bg); setColour (juce::PopupMenu::textColourId, fg); setColour (juce::PopupMenu::highlightedBackgroundColourId, fg.withAlpha (.14f)); setColour (juce::PopupMenu::highlightedTextColourId, fg); setColour (juce::PopupMenu::headerTextColourId, fg.withAlpha (.6f));
}
juce::Typeface::Ptr Look::getTypefaceForFont (const juce::Font& f) { return f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName() ? look::face (true) : LookAndFeel_V4::getTypefaceForFont (f); }
void Look::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h) { g.fillAll (day ? juce::Colour (0xffe4e6ea) : juce::Colour (0xff0c0d11)); g.setColour (look::ink (day).withAlpha (.35f)); g.drawRect (0, 0, w, h); g.setColour (look::ink (day)); g.setFont (look::serif (14)); g.drawFittedText (t, 6, 2, w - 12, h - 4, juce::Justification::centred, 4); }
void Look::drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool, int at, int size, bool over, bool) { g.setColour (look::ink (day).withAlpha (.15f)); g.fillRect ((float) x + (float) w / 2 - .5f, (float) y, 1.0f, (float) h); g.setColour (look::ink (day).withAlpha (over ? .9f : .6f)); look::needle (g, { (float) x + (float) w / 2, (float) at }, { (float) x + (float) w / 2, (float) (at + size) }, 5); }
bool Part::day() const { return ed.isDay(); }

// ------------------------------------------------------------ dials
Dial::Dial (Editor& e, int i, float radius) : Part (e), index (i), r (radius), p (*e.p.apvts.getParameter (paramDefs()[(size_t) i].id)) { p.addListener (this); setTooltip (paramDefs()[(size_t) i].tip); setRepaintsOnMouseActivity (false); const int s = (int) (r * 2 + (r > 60 ? 60 : 24)); setSize (s, s); }
Dial::~Dial() { p.removeListener (this); }
bool Dial::hitTest (int x, int y) { return std::hypot ((float) x - (float) getWidth() / 2, (float) y - (float) getHeight() / 2) < r + 7; }
void Dial::handleAsyncUpdate() { shown = look::clock()(); repaint(); if (index == id::decay) { if (auto* q = getParentComponent()) q->repaint (560, 806, 240, 28); } else if (auto* q = getParentComponent()) q->repaint (getBounds().expanded (12, 20)); }
void Dial::paint (juce::Graphics& g)
{
    const float cx = (float) getWidth() / 2, cy = (float) getHeight() / 2, v = p.getValue(), q = r * (r < 60 ? .84f : .96f); const bool big = r > 60; const int n = big ? 101 : 13; const float gap = big ? 9.0f : 3.0f, tl = big ? 6.0f : 3.5f;
    for (int i = 0; i < n; ++i) { const float a = -2.36f + 4.72f * (float) i / (float) (n - 1), l = tl * (big && i % 25 == 0 ? 1.9f : 1); g.setColour (ink ((float) i / (float) (n - 1) <= v + .005f ? .95f : over ? .45f : .30f)); g.drawLine (cx + std::sin (a) * (r + gap), cy - std::cos (a) * (r + gap), cx + std::sin (a) * (r + gap + l), cy - std::cos (a) * (r + gap + l), big ? 1.1f : .8f); }
    const float a = -2.36f + 4.72f * v, r0 = big ? .28f : .15f, r1 = big ? 1.20f : 1.02f; g.setColour (ink()); look::needle (g, { cx + std::sin (a) * q * r0, cy - std::cos (a) * q * r0 }, { cx + std::sin (a) * q * r1, cy - std::cos (a) * q * r1 }, big ? 6 : 3);
}
void Dial::mouseDown (const juce::MouseEvent& e) { if (e.mods.isPopupMenu()) return; held = true; from = p.getValue(); p.beginChangeGesture(); e.source.enableUnboundedMouseMovement (true); }
void Dial::mouseDrag (const juce::MouseEvent& e) { if (! held) return; const float k = e.mods.isShiftDown() ? 1400.0f : 260.0f; p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, from + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / k)); }
void Dial::mouseUp (const juce::MouseEvent&) { if (held) p.endChangeGesture(); held = false; }
void Dial::mouseDoubleClick (const juce::MouseEvent&) { p.beginChangeGesture(); p.setValueNotifyingHost (p.getDefaultValue()); p.endChangeGesture(); }
void Dial::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { p.beginChangeGesture(); p.setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, p.getValue() + w.deltaY * (e.mods.isShiftDown() ? .03f : .16f))); p.endChangeGesture(); }

// ------------------------------------------------------------ buttons, marks, words
/** soft light as a picture: gradients with see-through ends do not come out the same on every graphics driver */
static juce::Image glowRing (float r, float wide, bool day)
{
    const juce::int64 key = 0x61726368000000ll + juce::roundToInt (r * 4) * 4096 + juce::roundToInt (wide * 4) * 2 + (day ? 1 : 0); auto im = juce::ImageCache::getFromHashCode (key); if (im.isValid()) return im;
    const float R = r + wide * 2.4f; const int n = juce::roundToInt (R * 2 * 1.5f); im = juce::Image (juce::Image::ARGB, n, n, true, juce::SoftwareImageType()); juce::Image::BitmapData d (im, juce::Image::BitmapData::writeOnly); const auto c = day ? juce::Colour (0xff14151c) : juce::Colour (0xffc4d8ff);
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { const float u = (std::hypot ((float) x + .5f - (float) n / 2, (float) y + .5f - (float) n / 2) / 1.5f - r) / wide; juce::PixelARGB q ((juce::uint8) (255 * (u * u > 5.6f ? 0.0f : std::exp (-u * u))), c.getRed(), c.getGreen(), c.getBlue()); q.premultiply(); *(juce::PixelARGB*) d.getPixelPointer (x, y) = q; } juce::ImageCache::addImageToCache (im, key); return im;
}
static void halo (juce::Graphics& g, float cx, float cy, float r, float wide, float amount, bool day)
{   // light (or shade) that hugs a circle
    if (amount <= .004f) return; const float R = r + wide * 2.4f; g.setOpacity (juce::jmin (1.0f, amount)); g.drawImage (glowRing (r, wide, day), juce::Rectangle<float> (cx - R, cy - R, R * 2, R * 2)); g.setOpacity (1);
}
static juce::Image beam (bool day)
{   // the line that moves over the engraving, 24 wide, with its glow
    const juce::int64 key = 0x6265616d000000ll + (day ? 1 : 0); auto i = juce::ImageCache::getFromHashCode (key); if (i.isValid()) return i; i = juce::Image (juce::Image::ARGB, 48, 748, true, juce::SoftwareImageType()); juce::Image::BitmapData d (i, juce::Image::BitmapData::writeOnly); const auto c = look::ink (day);
    for (int y = 0; y < 748; ++y) for (int x = 0; x < 48; ++x) { const float u = ((float) x + .5f - 24) / 2, v = smooth01 (0, 150, (float) y) * smooth01 (748, 598, (float) y), k = juce::jmin (1.0f, .92f * std::exp (-u * u / .5f) + .20f * std::exp (-u * u / 14) + .06f * std::exp (-u * u / 50)); juce::PixelARGB q ((juce::uint8) (255 * k * v), c.getRed(), c.getGreen(), c.getBlue()); q.premultiply(); *(juce::PixelARGB*) d.getPixelPointer (x, y) = q; } juce::ImageCache::addImageToCache (i, key); return i;
}
void Round::paint (juce::Graphics& g)
{
    const float cx = (float) getWidth() / 2, cy = (float) getHeight() / 2; halo (g, cx, cy, r - 5, 15, glow + (over ? .16f : 0) + (down ? .2f : 0), day()); g.setColour (ink()); const float a = r * .84f, b = r * .25f;
    if (r > 60) { const float t = up ? turn : turn + kPi / 2; for (float s : { 1.0f, -1.0f }) look::needle (g, { cx + std::sin (t) * a * s, cy - std::cos (t) * a * s }, { cx + std::sin (t) * (up ? b : r * .42f) * s, cy - std::cos (t) * (up ? b : r * .42f) * s }, up ? 3.4f : 2.4f); }
    const auto f = look::sans (z); print (g, text.isEmpty() ? juce::String() : text.toUpperCase(), cx + z * .06f, cy + z * .36f, f);
}
void Round::mouseDown (const juce::MouseEvent&) { down = true; dragged = false; repaint(); }
void Round::mouseDrag (const juce::MouseEvent& e) { if (down && ! dragged && drag && e.getDistanceFromDragStart() > 6) { dragged = true; down = false; repaint(); drag(); } }
void Round::mouseUp (const juce::MouseEvent&) { const bool c = down && ! dragged; down = false; repaint(); if (c && click) click(); }
void Mark::paint (juce::Graphics& g)
{
    const bool on = juce::roundToInt (ed.p.value (id::source)) == source; const float cx = (float) getWidth() / 2, cy = 34, r = 22; if (on) halo (g, cx, cy, r, 7, day() ? .10f : .24f, day()); g.setColour (ink (on ? 1.0f : over ? .85f : .58f)); g.fillPath (look::seal (source), juce::AffineTransform::scale (r).translated (cx, cy)); g.setColour (ink (on ? 1.0f : .45f)); g.drawEllipse (cx - r, cy - r, r * 2, r * 2, on ? 1.0f : .75f); g.setColour (ink (on ? 1.0f : .78f)); print (g, source == 3 ? "Box" : sourceName (source), cx, cy + 39, look::serif (13.5f));
}
void Mark::mouseDown (const juce::MouseEvent&) { ed.p.set (id::source, (float) source); ed.refresh(); }
void Words::paint (juce::Graphics& g) { g.setColour (ink (over && (click || pull) ? 1.0f : alpha)); const auto f = serif ? look::serif (z) : look::sans (z); print (g, serif ? text : text.toUpperCase(), (float) getWidth() / 2, (float) getHeight() / 2 + z * .33f, f); }
void Words::mouseDown (const juce::MouseEvent& e) { last = e.position.y; if (click) click(); }
void Words::mouseDrag (const juce::MouseEvent& e) { if (pull) pull (last - e.position.y); last = e.position.y; }
void DayNight::paint (juce::Graphics& g)
{
    const float x = (float) getWidth() / 2, y = (float) getHeight() / 2, r = 9; g.setColour (ink (over ? 1.0f : .92f)); g.drawEllipse (x - r, y - r, r * 2, r * 2, 1); juce::Path h; const float t = ed.dayMix * kPi; h.addPieSegment (x - r, y - r, r * 2, r * 2, t, t + kPi, 0); g.fillPath (h);
    for (int i = 0; i < 8; ++i) { const float a = (float) i * kPi / 4 + t * .5f, l = i % 2 ? 3.0f : 5.5f; look::needle (g, { x + std::cos (a) * (r + 2.5f), y + std::sin (a) * (r + 2.5f) }, { x + std::cos (a) * (r + 2.5f + l), y + std::sin (a) * (r + 2.5f + l) }, 1.6f); }
}
void DayNight::mouseDown (const juce::MouseEvent&) { ed.setDay (! ed.isDay()); }

// ------------------------------------------------------------ the line of light
static constexpr float kT0 = 80, kT1 = 1280;
TimeLine::TimeLine (Editor& e) : Part (e) { setTooltip ("Drag along the line: how old the find is"); juce::Random r (5); std::vector<float> n (2060); for (auto& x : n) x = r.nextFloat() - .5f; brush.resize (2040); float s = 0; for (size_t i = 0; i < 2040; ++i) { brush[i] = (n[i] + .6f * n[i + 1]) * 1.9f; s += brush[i]; } }
void TimeLine::update (float d, float l) { l = std::round (l * 24) / 24; if (d == decay && l == level && side == (int) day()) return; decay = d; level = l; side = day(); draw(); repaint(); }
void TimeLine::draw()
{
    const int w = 2040, h = 195; if (! img.isValid()) img = juce::Image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType()); juce::Image::BitmapData b (img, juce::Image::BitmapData::writeOnly); const float hx = kT0 + (kT1 - kT0) * decay; const bool dy = day(); auto G = [] (float x, float s) { x /= s; x *= x; return x > 12 ? 0.0f : std::exp (-x); };
    std::vector<float> wd ((size_t) w), am ((size_t) w), ha ((size_t) w); for (int x = 0; x < w; ++x) { const float X = (float) x / 1.5f, q = G (X - hx, 150); wd[(size_t) x] = dy ? 1.2f + 1.6f * q : 1.5f + (2.6f + 2.2f * level) * q; am[(size_t) x] = dy ? .55f + .45f * G (X - hx, 260) : .32f + .95f * G (X - hx, 210); ha[(size_t) x] = (dy ? .42f + .10f * brush[(size_t) x] : (.55f + .20f * brush[(size_t) x]) * (.55f + .75f * level)) * G (X - hx, 330.0f + 90 * level); }
    const juce::Colour c = look::ink (dy); for (int y = 0; y < h; ++y) { const float dyy = (float) y / 1.5f - 65, hy = G (dyy, 32); auto* px = (juce::PixelARGB*) b.getLinePointer (y); for (int x = 0; x < w; ++x) { const float core = std::abs (dyy) < 16 ? G (dyy, wd[(size_t) x]) * am[(size_t) x] : 0.0f, hh = hy * ha[(size_t) x], v = juce::jlimit (0.0f, 1.0f, dy ? 1 - (1 - core) * (1 - hh) : core + hh); juce::PixelARGB q ((juce::uint8) (v * 255), c.getRed(), c.getGreen(), c.getBlue()); q.premultiply(); px[x] = q; } }
}
void TimeLine::paint (juce::Graphics& g)
{
    g.drawImage (img, getLocalBounds().toFloat()); static const char* n[] { "today", "1 year", "10 years", "50 years", "100 years", "forgotten" }; static const float u[] { 0, .18f, .37f, .62f, .82f, 1 };
    for (int i = 0; i < 6; ++i) { const float x = kT0 + (kT1 - kT0) * u[i]; const bool on = std::abs (u[i] - decay) < .035f; g.setColour (ink (.8f)); look::needle (g, { x, 58 }, { x, 66 }, 1.6f); g.setColour (ink (on ? 1.0f : .74f)); print (g, n[i], x, 52, look::serif (14.5f)); }
    const float hx = kT0 + (kT1 - kT0) * decay; g.setColour (ink()); look::needle (g, { hx, 63 }, { hx, 77 }, 3);
}
void TimeLine::mouseDown (const juce::MouseEvent& e) { auto* q = ed.p.apvts.getParameter ("decay"); q->beginChangeGesture(); mouseDrag (e); }
void TimeLine::mouseDrag (const juce::MouseEvent& e) { ed.p.apvts.getParameter ("decay")->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, (e.position.x - kT0) / (kT1 - kT0))); }
void TimeLine::mouseUp (const juce::MouseEvent&) { ed.p.apvts.getParameter ("decay")->endChangeGesture(); }

// ------------------------------------------------------------ the engraving
Plate::Plate (Editor& e) : Part (e) { setTooltip ("Click a piece to hear it. Pads 36 to 43 play the eight pieces, 44 to 51 the same backwards, from 52 up the whole find (60 = as found)."); }
int Plate::pieceAt (P q) const { return juce::jlimit (0, 7, (int) ((q.x - Plant::X0) / (Plant::X1 - Plant::X0) * 8)); }
void Plate::mouseDown (const juce::MouseEvent& e) { ed.p.setPreview (false); touched = pieceAt (e.position); ed.p.touchPiece (touched); }
void Plate::mouseDrag (const juce::MouseEvent& e) { if (const int k = pieceAt (e.position); k != touched) { touched = k; ed.p.touchPiece (k); } }
void Plate::mouseUp (const juce::MouseEvent&) { touched = -1; ed.p.touchPiece (-1); }
void Plate::setPlant (std::shared_ptr<const Plant> q) { art.set (std::move (q)); grown = 0; }
void Plate::tick (double now, double dt)
{
    juce::ignoreUnused (now); const float at = ed.p.engine.uiPlace.load(), lv = juce::jmin (1.0f, ed.p.level.load() * 1.5f), gap = ed.p.engine.decay.gapNow.load(); glow += (lv - glow) * juce::jmin (1.0f, (float) dt * 14); flick += (gap - flick) * juce::jmin (1.0f, (float) dt * 30); const unsigned pc = ed.p.engine.uiPieces.load(); const float d = ed.p.value (id::decay) * .01f;
    if (pc != lit) { lit = pc; repaint (0, 470, kW, 24); } const float was = place; place = at;
    const auto r = art.update (d, grown, at, glow * (1 - .8f * flick), day()); if (! r.isEmpty()) repaint (r); if (was >= 0 && at < 0) repaint (0, Plant::Top, kW, Plant::H);
    // what breaks off
    if (at >= 0 && art.has() && grown >= 1) { const float x = Plant::X0 + (Plant::X1 - Plant::X0) * at, e = juce::jmin (1.0f, eaten (d, at)); if (const auto& st = art.get()->stem; ! st.empty() && rnd.nextFloat() < e * (.35f + lv) * (float) dt * 40) { const auto& s = st[(size_t) juce::jlimit (0, (int) st.size() - 1, (int) (at * (float) st.size()))]; specks.push_back ({ x + rnd.nextFloat() * 30 - 15, s.y + (rnd.nextFloat() - .5f) * 250, 14 + rnd.nextFloat() * 46, rnd.nextFloat() * 26 - 8, 1, .5f + rnd.nextFloat() * 1.3f }); } }
    if (! specks.empty()) { juce::Rectangle<float> a; for (auto& s : specks) { a = a.getUnion ({ s.x - 4, s.y - 4, 12, 10 }); s.x += s.vx * (float) dt; s.y += s.vy * (float) dt; s.vy += 16 * (float) dt; s.life -= (float) dt * .75f; a = a.getUnion ({ s.x - 4, s.y - 4, 12, 10 }); } specks.erase (std::remove_if (specks.begin(), specks.end(), [] (const Speck& s) { return s.life <= 0; }), specks.end()); repaint (a.getSmallestIntegerContainer()); }
}
void Plate::paint (juce::Graphics& g)
{
    art.paint (g); const bool dy = day(); g.setColour (ink (.9f)); for (auto& s : specks) { g.setColour (ink (.85f * juce::jlimit (0.0f, 1.0f, s.life))); g.fillEllipse (s.x - s.r, s.y - s.r * .7f, s.r * 2, s.r * 1.4f); }
    if (place >= 0) { const float x = Plant::X0 + (Plant::X1 - Plant::X0) * place, a = 1 - .75f * flick; juce::ignoreUnused (dy); g.setOpacity (a * (.72f + .28f * glow)); g.drawImage (beam (dy), juce::Rectangle<float> (x - 12, 96, 24, 374)); g.setOpacity (1); }
    static const char* n[] { "I", "II", "III", "IV", "V", "VI", "VII", "VIII" }; const int now = place >= 0 && lit == 0 ? juce::jlimit (0, 7, (int) (place * 8)) : -1; for (int i = 0; i < 8; ++i) { const bool on = (lit >> i & 1) != 0 || i == now; g.setColour (ink (on ? 1.0f : .58f)); print (g, n[i], Plant::X0 + (Plant::X1 - Plant::X0) * ((float) i + .5f) / 8, 486, look::serif (on ? 16.0f : 14.0f)); }
}

// ------------------------------------------------------------ the shelf
Shelf::Shelf (Editor& e) : Part (e), list (e, *this) { addAndMakeVisible (view); view.setViewedComponent (&list, false); view.setScrollBarsShown (true, false); view.setScrollBarThickness (10); }
void Shelf::refresh() { all = ed.p.entries(); shown.clear(); for (auto& e : all) if (filter < 0 || (filter == 6 ? e.factory < 0 : e.source == filter)) shown.push_back (e); list.setSize (1060, juce::jmax (view.getHeight(), ((int) shown.size() + 2) / 3 * 84)); repaint(); }
void Shelf::open() { refresh(); setVisible (true); toFront (false); }
void Shelf::resized() { view.setBounds (210, 26, 1076, getHeight() - 44); }
void Shelf::paint (juce::Graphics& g)
{
    const bool d = day(); g.setColour (d ? juce::Colour (0xf4d3d5da) : juce::Colour (0xf4060709)); g.fillRect (getLocalBounds()); g.setColour (ink (.35f)); g.drawRect (getLocalBounds().toFloat(), .8f); g.fillRect (190.0f, 26.0f, .8f, (float) getHeight() - 52);
    for (int i = -1; i < 7; ++i) { const float y = 52 + (float) (i + 1) * 40; const bool on = i == filter; int n = 0; for (auto& e : all) n += i < 0 || (i == 6 ? e.factory < 0 : e.source == i); g.setColour (ink (on ? 1.0f : .65f)); if (i >= 0 && i < 6) g.fillPath (look::seal (i), juce::AffineTransform::scale (10).translated (40, y - 5)); print (g, i < 0 ? "All finds" : i == 6 ? "Kept" : sourceName (i), 62, y, look::serif (18), juce::Justification::left); print (g, juce::String (n), 172, y, look::serif (13), juce::Justification::right); if (on) look::needle (g, { 12, y - 5 }, { 28, y - 5 }, 3); }
    if (filter == 6 && shown.empty()) { g.setColour (ink (.7f)); print (g, "Nothing kept yet. KEEP puts a find here.", 740, 120, look::serif (19)); }
}
void Shelf::mouseDown (const juce::MouseEvent& e) { if (e.x < 190) { const int i = (e.y - 26) / 40 - 1; if (i >= -1 && i < 7) { filter = i; refresh(); view.setViewPosition (0, 0); } } }
int Shelf::List::at (juce::Point<int> q) const { const int c = q.x / 353, r = q.y / 84, i = r * 3 + c; return c < 3 && i < (int) shelf.shown.size() ? i : -1; }
void Shelf::List::mouseMove (const juce::MouseEvent& e) { if (const int h = at (e.getPosition()); h != hot) { hot = h; repaint(); } }
void Shelf::List::mouseUp (const juce::MouseEvent& e)
{
    const int i = at (e.getPosition()); if (i < 0 || e.mouseWasDraggedSinceMouseDown()) return; const auto x = shelf.shown[(size_t) i];
    if (e.mods.isPopupMenu()) { if (x.factory < 0) { juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); m.addItem ("Throw away", [this, x] { ed.p.forget (x); shelf.refresh(); }); m.showMenuAsync (juce::PopupMenu::Options().withMousePosition()); } return; }
    ed.p.take (x); ed.p.setPreview (true); ed.showShelf (false);
}
void Shelf::List::paint (juce::Graphics& g)
{
    const auto clip = g.getClipBounds(); const int now = juce::roundToInt (ed.p.value (id::find)), src = juce::roundToInt (ed.p.value (id::source));
    for (int i = 0; i < (int) shelf.shown.size(); ++i) { const juce::Rectangle<int> r (i % 3 * 353, i / 3 * 84, 345, 78); if (! r.intersects (clip)) continue; const auto& e = shelf.shown[(size_t) i]; const bool on = e.seed == now && e.source == src; const float x = (float) r.getX(), y = (float) r.getY(); if (i == hot || on) { g.setColour (ink (on ? .13f : .07f)); g.fillRect (r); } g.setColour (ink (on ? 1.0f : .72f)); g.fillPath (look::seal (e.source), juce::AffineTransform::scale (17).translated (x + 38, y + 38)); g.drawEllipse (x + 21, y + 21, 34, 34, .8f); g.setColour (ink()); print (g, e.name, x + 72, y + 36, look::serif (20), juce::Justification::left); g.setColour (ink (.66f)); print (g, e.sub, x + 72, y + 55, look::serif (14), juce::Justification::left); print (g, juce::String (e.seed).paddedLeft ('0', 4), x + 334, y + 20, look::serif (12), juce::Justification::right); }
}

// ------------------------------------------------------------ the panel
const juce::Image& Editor::Root::face (bool d, float scale)
{
    const int i = d ? 1 : 0; if (! full[i].isValid()) full[i] = juce::ImageCache::getFromMemory (d ? ArchiveData::face_day_jpg : ArchiveData::face_night_jpg, d ? ArchiveData::face_day_jpgSize : ArchiveData::face_night_jpgSize);
    if (std::abs (fitted[i] - scale) > .0005f) { fitted[i] = scale; const int w = juce::jmax (1, juce::roundToInt (kW * scale)), h = juce::jmax (1, juce::roundToInt (kH * scale)); fit[i] = std::abs (scale - 2) < .001f ? full[i] : full[i].rescaled (w, h, juce::Graphics::highResamplingQuality); } return fit[i];
}
void Editor::Root::paint (juce::Graphics& g)
{
    const float s = juce::jlimit (.3f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const float m = ed.dayMix; const juce::Rectangle<float> all (0, 0, kW, kH); g.setImageResamplingQuality (juce::Graphics::mediumResamplingQuality);
    if (m < 1) g.drawImage (face (false, s), all); if (m > 0) { g.setOpacity (m); g.drawImage (face (true, s), all); g.setOpacity (1); }
    const auto ik = look::ink (ed.day); g.setColour (ik); print (g, yearsText (ed.p.value (id::decay)), 680, 822, look::serif (18));
}
Editor::Editor (Processor& q) : AudioProcessorEditor (q), Thread ("ARCHIVE gardener"), p (q), find (*this, 87, true, 14), again (*this, 55, true, 9.5f), keep (*this, 87, false, 13), drag (*this, 55, true, 9.5f), plate (*this), line (*this), shelf (*this), sky (*this), root (*this), title (*this, true, 22), number (*this, true, 14), key (*this, true, 14), tempo (*this, true, 14), bars (*this, true, 14), level (*this, false, 9.5f), toShelf (*this, false, 9.5f)
{
    setLookAndFeel (&laf); day = (bool) p.apvts.state.getProperty ("day", false); dayMix = day ? 1.0f : 0.0f; laf.day = day; laf.colours(); addAndMakeVisible (root); auto put = [this] (juce::Component& c, float cx, float cy, int w, int h) { root.addAndMakeVisible (c); c.setBounds (juce::roundToInt (cx - (float) w / 2), juce::roundToInt (cy - (float) h / 2), w, h); };
    root.addAndMakeVisible (plate); plate.setBounds (0, 0, kW, 494); plate.setInterceptsMouseClicks (true, false); root.addAndMakeVisible (line); line.setBounds (0, 460, kW, 130);
    dials.resize (id::count); auto add = [&] (int i, float r, float x, float y) { dials[(size_t) i] = std::make_unique<Dial> (*this, i, r); const int z = dials[(size_t) i]->getWidth(); put (*dials[(size_t) i], x, y, z, z); }; add (id::decay, 98, 680, 676); for (int i = 0; i < 8; ++i) { const float a = kTau * ((float) i + .5f) / 8 - kPi / 2; add (id::tape + i, 20, 1005 + std::cos (a) * 100, 680 + std::sin (a) * 100); }
    for (int i = 0; i < 6; ++i) { const float a = kTau * (float) i / 6 - kPi / 2; marks.push_back (std::make_unique<Mark> (*this, i)); put (*marks.back(), 355 + std::cos (a) * 94, 684 + std::sin (a) * 94 + 7, 78, 82); }
    put (find, 92.5f, 625, 250, 250); put (again, 92.5f, 787, 180, 180); put (keep, 1267.5f, 625, 250, 250); put (drag, 1267.5f, 787, 180, 180); put (title, 680, 47, 520, 28); put (number, 680, 25, 90, 18); put (key, 610, 70, 100, 20); put (tempo, 684, 70, 60, 20); put (bars, 744, 70, 60, 20); put (level, 1176, 27, 110, 24); put (toShelf, 1270, 27, 70, 28); put (sky, 1333, 27, 40, 40); toShelf.text = ""; title.alpha = 1; for (auto* w : { &number, &key, &tempo, &bars }) w->alpha = .8f; level.alpha = .8f;
    find.text = "Find"; find.setTooltip ("Dig up another recording that never existed"); find.click = [this] { p.digUp(); refresh(); }; again.setTooltip ("Play the whole find, or stop it"); again.click = [this] { p.setPreview (! p.previewing()); refresh(); };
    keep.setTooltip ("Put this find on your shelf"); keep.click = [this] { if (p.keep()) keptAt = last; refresh(); }; drag.text = "Drag"; drag.setTooltip ("Drag this into the song, or click to save it as a WAV file: the find as it sounds now, one clean loop");
    drag.drag = [this] { const auto f = p.exportWav (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ARCHIVE")); if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }; drag.click = [this] { const auto f = p.exportWav (Processor::folder ("Exports")); if (f.existsAsFile()) f.revealToUser(); };
    title.click = toShelf.click = [this] { showShelf (! shelf.isVisible()); }; toShelf.setTooltip ("48 finds, and the ones you kept"); number.setTooltip ("Type a number to dig there"); number.click = [this] { auto* w = new juce::AlertWindow ("Find no.", "0 to 9999", juce::MessageBoxIconType::NoIcon, this); w->addTextEditor ("n", juce::String (juce::roundToInt (p.value (id::find)))); w->addButton ("Dig", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey)); w->enterModalState (true, juce::ModalCallbackFunction::create ([this, w] (int r) { if (r == 1) { p.set (id::find, (float) juce::jlimit (0, 9999, w->getTextEditorContents ("n").getIntValue())); refresh(); } }), true); };
    key.click = [this] { menu (id::key, key); }; tempo.click = [this] { menu (id::tempo, tempo); }; bars.click = [this] { menu (id::bars, bars); }; key.setTooltip ("Key"); tempo.setTooltip ("Tempo: as found, or follow the song"); bars.setTooltip ("Length"); level.setTooltip (paramDefs()[id::level].tip); level.pull = [this] (float d) { p.set (id::level, juce::jlimit (-48.0f, 6.0f, p.value (id::level) + d * .15f)); refresh(); };
    root.addChildComponent (shelf); shelf.setBounds (30, 88, 1300, 432); p.addChangeListener (this); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) kW / kH); setResizeLimits (816, 510, 2720, 1700); float fit = .94f; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) fit = juce::jlimit (.6f, 1.25f, (float) juce::jmin (d->userArea.getWidth() * .86 / kW, d->userArea.getHeight() * .84 / kH)); setSize (juce::roundToInt (kW * fit), juce::roundToInt (kH * fit)); refresh(); startThread (juce::Thread::Priority::low); asked = true; notify(); last = look::clock()(); startTimerHz (30);
}
Editor::~Editor() { stopTimer(); p.setPreview (false); p.touchPiece (-1); p.removeChangeListener (this); signalThreadShouldExit(); notify(); stopThread (4000); setLookAndFeel (nullptr); }
void Editor::resized() { root.setTransform (juce::AffineTransform::scale ((float) getWidth() / kW)); root.setBounds (0, 0, kW, kH); }
void Editor::setDay (bool d) { day = d; p.apvts.state.setProperty ("day", d, nullptr); laf.day = d; laf.colours(); }
void Editor::showShelf (bool on) { if (on) shelf.open(); else shelf.setVisible (false); }
void Editor::menu (int i, juce::Component& c) { juce::PopupMenu m; m.setLookAndFeel (&laf); const auto a = juce::StringArray::fromTokens (paramDefs()[(size_t) i].choices, "|", ""); const int now = juce::roundToInt (p.value (i)); for (int k = 0; k < a.size(); ++k) m.addItem (i == id::bars ? a[k] + " bars" : a[k], true, k == now, [this, i, k] { p.set (i, (float) k); refresh(); }); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (c)); }
void Editor::refresh()
{
    const auto f = p.find(); auto say = [] (Words& w, const juce::String& t) { if (w.text != t) { w.text = t; w.repaint(); } }; say (title, p.title() + ", " + p.subtitle()); say (number, "No. " + juce::String (juce::roundToInt (p.value (id::find))).paddedLeft ('0', 4));
    if (f != nullptr) { say (key, f->keyName()); say (tempo, juce::String (juce::roundToInt (f->score.bpm)) + " bpm"); say (bars, juce::String (f->spec.bars) + " bars"); } say (level, "Level " + formatValue (paramDefs()[id::level], p.value (id::level)));
    const juce::String a = p.previewing() ? "Stop" : "Again", k = p.isKept() ? "Kept" : "Keep"; if (again.text != a) { again.text = a; again.repaint(); } if (keep.text != k) { keep.text = k; keep.repaint(); } for (auto& m : marks) m->repaint(); if (shelf.isVisible()) shelf.repaint();
}
void Editor::changeListenerCallback (juce::ChangeBroadcaster*) { refresh(); asked = true; notify(); }
void Editor::run()
{
    while (! threadShouldExit())
    {
        if (asked.exchange (false)) { if (const auto f = p.find(); f != nullptr && (f->spec.seed != have[0] || f->spec.source != have[1] || f->spec.bars != have[2])) { growing = true; if (auto q = Plant::grow (*f, this)) { have[0] = f->spec.seed; have[1] = f->spec.source; have[2] = f->spec.bars; const juce::ScopedLock l (plantLock); ready = q; } growing = false; } }
        else wait (200);
    }
}
void Editor::waitForPlant() { for (int i = 0; i < 2000 && (asked || growing || p.digging()); ++i) juce::Thread::sleep (5); }
void Editor::tick (double now)
{
    const double dt = juce::jlimit (0.0, .1, now - last); last = now; const bool busy = p.digging() || growing || juce::roundToInt (p.value (id::find)) != have[0] || juce::roundToInt (p.value (id::source)) != have[1];
    if (! growing && ! asked) if (const auto f = p.find(); f != nullptr && (f->spec.seed != have[0] || f->spec.source != have[1] || f->spec.bars != have[2])) { asked = true; notify(); }
    std::shared_ptr<Plant> fresh; { const juce::ScopedLock l (plantLock); if (ready != nullptr && plate.grown <= .02f) std::swap (fresh, ready); waiting = ready != nullptr; } if (fresh != nullptr) { plate.setPlant (fresh); plate.repaint(); }
    if (waiting || (busy && plate.art.has() && plate.grown > 0 && p.digging())) plate.grown = waiting || busy ? juce::jmax (0.0f, plate.grown - (float) dt * 3.4f) : plate.grown; else if (plate.art.has() && plate.grown < 1) plate.grown = juce::jmin (1.0f, plate.grown + (float) dt / 2.6f);
    if (const float to = day ? 1.0f : 0.0f; dayMix != to) { dayMix = to > dayMix ? juce::jmin (to, dayMix + (float) dt * 2.2f) : juce::jmax (to, dayMix - (float) dt * 2.2f); root.repaint(); }
    const float lv = juce::jmin (1.0f, p.level.load() * 1.4f); plate.tick (now, dt); line.update (p.value (id::decay) * .01f, lv);
    const float g0 = day ? .16f : .30f, g1 = busy ? g0 + .28f * (.5f + .5f * std::sin ((float) now * 9)) : g0 + (p.previewing() ? .12f * lv : 0.0f); const float g = std::round (g1 * 50) / 50; const bool spin = busy || find.turn != 0; if (spin) { find.turn += (float) dt * 7; if (! busy && find.turn >= kPi) find.turn = 0; else if (busy) find.turn = std::fmod (find.turn, kPi); } if (g != find.glow || spin) { find.glow = g; find.repaint(); }
    const float kg = juce::jmax (0.0f, 1 - (float) (now - keptAt) / 1.2f) * .5f; if (std::abs (kg - keep.glow) > .01f || (kg == 0 && keep.glow != 0)) { keep.glow = kg; keep.repaint(); } if (((int) (now * 5)) != ((int) ((now - dt) * 5))) refresh();
}
} // namespace archive
