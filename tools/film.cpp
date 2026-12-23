// Pictures, a mouse test and films of the real plug-in.
//   archive_film test                 plays with the panel as a person would
//   archive_film shots DIR            stills, night and day
//   archive_film film DIR             the preview: raw 1920x1080 pictures to stdout, the sound to DIR/archive.wav (STILL=n: one picture)
#include "Editor.h"
#include "ArchiveData.h"
#include <set>
using namespace archive;
static void save (const juce::Image& i, const juce::File& f) { f.deleteFile(); juce::FileOutputStream o (f); juce::JPEGImageFormat j; j.setQuality (0.93f); j.writeImageToStream (i, o); }
static double t = 10.0;
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
struct Stage
{
    Processor p; std::unique_ptr<Editor> ed; juce::AudioBuffer<float> b; juce::MidiBuffer m; std::vector<float> L, R; bool tape = false;
    explicit Stage (int block = 1600) : b (2, block) { p.setNonRealtime (true); p.setPlayConfigDetails (0, 2, 48000, block); p.prepareToPlay (48000, block); ed.reset (dynamic_cast<Editor*> (p.createEditor())); ed->setSize (kW, kH); ed->setVisible (true); settle(); }
    void settle() { pump (60); for (int i = 0; i < 400 && (p.digging() || p.find()->spec.seed != juce::roundToInt (p.value (id::find)) || p.find()->spec.source != juce::roundToInt (p.value (id::source))); ++i) pump (10); pump (60); ed->tick (t); pump (20); ed->waitForPlant(); }
    /** one block of sound and the picture that belongs to it */
    void step() { b.clear(); p.processBlock (b, m); m.clear(); t += b.getNumSamples() / 48000.0; ed->tick (t); if (tape) for (int i = 0; i < b.getNumSamples(); ++i) { L.push_back (b.getSample (0, i)); R.push_back (b.getSample (1, i)); } }
    void run (double sec) { for (int i = (int) (sec * 48000 / b.getNumSamples()); --i >= 0;) step(); }
    juce::Image shot (float scale = 1) { return ed->createComponentSnapshot (ed->getLocalBounds(), true, scale); }
    juce::Component* at (float x, float y) { auto* c = ed->getComponentAt (juce::roundToInt (x), juce::roundToInt (y)); return c; }
    void mouse (float x, float y, float x2, float y2, bool up = true)
    {
        auto* c = at (x, y); if (c == nullptr) return; auto src = juce::Desktop::getInstance().getMainMouseSource(); const auto now = juce::Time::getCurrentTime(); const auto a = c->getLocalPoint (ed.get(), juce::Point<float> (x, y)), z = c->getLocalPoint (ed.get(), juce::Point<float> (x2, y2));
        auto ev = [&] (juce::Point<float> q) { return juce::MouseEvent (src, q, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, now, a, now, 1, q != a); }; c->mouseDown (ev (a)); if (z != a) { c->mouseDrag (ev ((a + z) * .5f)); c->mouseDrag (ev (z)); } if (up) c->mouseUp (ev (z)); pump (5);
    }
};
static void wav (const juce::File& f, const std::vector<float>& L, const std::vector<float>& R) { f.deleteFile(); juce::WavAudioFormat w; std::unique_ptr<juce::AudioFormatWriter> o (w.createWriterFor (f.createOutputStream().release(), 48000, 2, 24, {}, 0)); const float* c[] { L.data(), R.data() }; o->writeFromFloatArrays (c, 2, (int) L.size()); }

struct Tempo : juce::AudioPlayHead { juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (140.0); return i; } };
/** the preview: 140 bpm; raw pictures go to standard output, the sound of the plug-in to DIR/archive.wav */
static int film (const juce::File& dir)
{
    dir.createDirectory(); static Tempo tempo; Stage s; auto& p = s.p; p.setPlayHead (&tempo); const double bar = 4 * 60 / 140.0; const int only = juce::SystemStats::getEnvironmentVariable ("STILL", "-1").getIntValue(); const float FW = 1920, FH = 1080;
    // the plug-in starts empty: the first find is dug up on camera
    p.set (id::find, 3932); p.set (id::source, sPiano); p.set (id::decay, 0); p.set (id::room, 60); s.settle(); s.run (.2); s.ed->plate.grown = 0; s.ed->plate.setPlant (nullptr); s.tape = true;
    struct Cue { double at; std::function<void()> go; }; std::vector<Cue> cue; auto at = [&] (double b, std::function<void()> f) { cue.push_back ({ b * bar, std::move (f) }); };
    auto fade = [&] (int prm, double b0, double b1, float a, float z) { for (double b = b0; b <= b1 + 1e-6; b += .03) at (b, [&p, prm, a, z, b, b0, b1] { const double u = juce::jlimit (0.0, 1.0, (b - b0) / (b1 - b0)); const float k = (float) (u * u * (3 - 2 * u)); if (auto* q = p.apvts.getParameter (paramDefs()[(size_t) prm].id)) q->setValueNotifyingHost (q->convertTo0to1 (a + (z - a) * k)); }); };
    auto source = [&] (double b, int src) { at (b, [&s, src] { s.p.setPreview (false); s.p.set (id::source, (float) src); s.settle(); s.p.setPreview (true); }); }; auto pad = [&] (double b, double len, int n, float v) { at (b, [&s, n, v] { s.m.addEvent (juce::MidiMessage::noteOn (1, n, v), 0); }); at (b + len - .012, [&s, n] { s.m.addEvent (juce::MidiMessage::noteOff (1, n), 0); }); };
    at (1, [&s] { s.p.set (id::find, 417); s.settle(); s.p.setPreview (true); }); fade (id::decay, 5, 8.6, 0, 84); fade (id::decay, 8.75, 9, 84, 37);
    source (9, sStrings); source (13, sBox); at (13, [&s] { s.ed->setDay (true); }); at (16.9, [&s] { s.p.setPreview (false); }); at (17, [&s] { s.p.set (id::source, (float) sVoice); s.settle(); s.p.set (id::release, 90); s.p.set (id::decay, 46); s.p.set (id::gaps, 34); s.ed->setDay (false); });
    for (int two = 0; two < 4; ++two) { const double b = 17 + two * 2; const int o = two % 2 ? 4 : 0; struct H { double st, len; int n; }; const std::vector<H> h = two < 3 ? std::vector<H> { { 0, 5.6, 36 + o }, { 6, 5.6, 38 + o }, { 12, 3.6, 36 + o }, { 16, 5.6, 45 + o }, { 22, 1.8, 39 + o }, { 24, 1.8, 39 + o }, { 26, 5.6, 47 + o } } : std::vector<H> { { 0, 5.6, 36 }, { 6, 5.6, 42 }, { 12, 3.6, 39 }, { 16, 1.8, 43 }, { 18, 1.8, 43 }, { 20, .9, 43 }, { 21, .9, 43 }, { 22, .9, 43 }, { 23, .9, 43 }, { 24, 7.6, 51 } }; for (auto& x : h) pad (b + x.st / 16, x.len / 16, x.n, .98f); }
    at (25, [&s] { s.p.set (id::source, (float) sChoir); s.settle(); s.p.set (id::decay, 30); s.p.setPreview (true); }); at (25.6, [&s] { s.ed->showShelf (true); }); at (27.2, [&s] { s.ed->showShelf (false); }); fade (id::decay, 27.4, 31.4, 30, 100);
    std::stable_sort (cue.begin(), cue.end(), [] (const Cue& a, const Cue& b) { return a.at < b.at; });
    // where the hand is: bar, x, y, pressed
    struct Hand { double b; float x, y; bool down; }; const std::vector<Hand> hand { { 0, 420, 420, false }, { .55, 150, 610, false }, { .95, 100, 640, false }, { 1, 100, 640, true }, { 1.12, 100, 640, false }, { 2, 230, 560, false }, { 4.6, 90, 531, false }, { 5, 80, 531, true }, { 8.6, 1088, 531, true }, { 9, 524, 531, true }, { 9.02, 436, 640, true }, { 9.15, 436, 645, false }, { 12.6, 360, 780, false }, { 13, 355, 778, true }, { 13.15, 355, 780, false }, { 14, 700, 610, false }, { 17, 700, 600, false }, { 25.1, 1180, 90, false }, { 25.6, 1270, 30, true }, { 25.75, 1268, 34, false }, { 27, 420, 160, false }, { 27.2, 412, 158, true }, { 27.4, 480, 531, false }, { 27.45, 440, 531, true }, { 31.4, 1280, 531, true }, { 31.6, 1290, 560, false }, { 99, 1290, 560, false } };
    // camera: bar, centre, height of the panel that fills the picture
    struct Cam { double b; float x, y, h; bool cut; }; const std::vector<Cam> cam { { 0, 300, 600, 420, false }, { .9, 260, 610, 440, false }, { 1.9, 560, 400, 640, false }, { 4.6, 640, 382, 765, false }, { 5, 420, 440, 560, true }, { 8.6, 960, 400, 620, false }, { 9, 380, 640, 420, true }, { 10.2, 560, 420, 700, false }, { 13, 640, 382, 765, false }, { 13.6, 560, 440, 765, false }, { 17, 700, 330, 660, false }, { 17.01, 440, 335, 480, true }, { 19, 600, 335, 490, false }, { 19.01, 960, 335, 480, true }, { 21, 840, 335, 490, false }, { 21.01, 680, 425, 960, true }, { 24, 680, 382, 765, false }, { 25, 680, 340, 620, false }, { 25.01, 800, 300, 600, true }, { 27.2, 620, 330, 640, false }, { 28.4, 680, 400, 765, false }, { 31, 680, 425, 930, false }, { 99, 680, 425, 1000, false } };
    struct Cap { double a, b; const char *t, *u; }; const std::vector<Cap> cap { { 1.7, 4.8, "Find a recording that never existed", "Every number holds a melody, an instrument and a story" }, { 5.2, 8.8, "Let it decay", "Sound and engraving age together, from today to forgotten" }, { 9.5, 12.8, "The same notes, another source", "Choir, strings, piano, music box, organ, voice" }, { 13.4, 16.8, "By day, by night", "" }, { 17.3, 20.8, "Eight pieces to chop", "Pads 36 to 43, and 44 to 51 backwards" }, { 21.2, 24.8, "It follows your song", "Played anew at your tempo, never stretched" }, { 25.5, 27.3, "48 finds on the shelf", "Keep your own, drag them in as WAV" } };
    auto ez = [] (double u) { u = juce::jlimit (0.0, 1.0, u); return (float) (u * u * (3 - 2 * u)); }; const int frames = (int) (33.6 * bar * 30); size_t c = 0; auto* raw = stdout; juce::Image frame (juce::Image::RGB, (int) FW, (int) FH, true); std::vector<char> row ((size_t) (FW * 3));
    for (int f = 0; f < frames; ++f)
    {
        const double b = f / 30.0 / bar; while (c < cue.size() && cue[c].at <= f / 30.0 + 1e-6) cue[c++].go(); s.step(); if (only >= 0 && f != only) continue; if (only >= 0) pump (30);
        size_t k = 0; while (k + 1 < cam.size() && cam[k + 1].b <= b) ++k; const auto& A = cam[k]; const auto& B = cam[juce::jmin (k + 1, cam.size() - 1)]; const float u = B.cut ? 0 : ez ((b - A.b) / juce::jmax (1e-6, B.b - A.b)); float h = A.h * std::pow (B.h / A.h, u), x = A.x + (B.x - A.x) * u, y = A.y + (B.y - A.y) * u; if (B.cut) { const float d = (float) ((b - A.b) / (B.b - A.b)); h *= 1 - .03f * d; } const float z = FH / h, w = FW / z; if (w < kW) x = juce::jlimit (w / 2, kW - w / 2, x); else x = kW / 2.0f; if (h < kH) y = juce::jlimit (h / 2, kH - h / 2, y); else y = kH / 2.0f;
        const auto see = juce::Rectangle<float> (x - w / 2, y - h / 2, w, h).getIntersection ({ 0, 0, kW, kH }).getSmallestIntegerContainer().getIntersection ({ 0, 0, kW, kH }); const auto pic = s.ed->createComponentSnapshot (see, true, z); const float dm = s.ed->dayMix; const bool dy = dm > .5f;
        {
            juce::Graphics g (frame); g.fillAll (juce::Colour (0xff050609).interpolatedWith (juce::Colour (0xffb9bbc1), dm)); const juce::Rectangle<float> to (FW / 2 + ((float) see.getX() - x) * z, FH / 2 + ((float) see.getY() - y) * z, (float) see.getWidth() * z, (float) see.getHeight() * z); g.drawImage (pic, to);
            size_t q = 0; while (q + 1 < hand.size() && hand[q + 1].b <= b) ++q; const auto& ha = hand[q]; const auto& hb = hand[juce::jmin (q + 1, hand.size() - 1)]; const float v = ez ((b - ha.b) / juce::jmax (1e-6, hb.b - ha.b)); float px = ha.x + (hb.x - ha.x) * v, py = ha.y + (hb.y - ha.y) * v; if (b >= 5 && b < 9 || b >= 27.45 && b < 31.4) px = 80 + 12 * p.value (id::decay);
            const bool hidden = (b > 14.5 && b < 24.8) || (b > 2.4 && b < 4.2) || (b > 10.5 && b < 12.2) || b > 31.8; if (! hidden) { const juce::Point<float> t0 (FW / 2 + (px - x) * z, FH / 2 + (py - y) * z); juce::Path a; a.startNewSubPath (0, 0); a.lineTo (0, 30); a.lineTo (7.5f, 23.5f); a.lineTo (13, 35.5f); a.lineTo (18, 33); a.lineTo (12.5f, 21.5f); a.lineTo (22, 21); a.closeSubPath(); const auto tr = juce::AffineTransform::scale (ha.down ? 1.12f : 1.3f).translated (t0); g.setColour (juce::Colours::white); g.fillPath (a, tr); g.setColour (juce::Colour (0xff101116)); g.strokePath (a, juce::PathStrokeType (1.8f), tr); }
            for (auto& e : cap) if (b > e.a && b < e.b) { const float al = juce::jmin (1.0f, (float) juce::jmin (b - e.a, e.b - b) * 3.2f); const auto bg = dy ? juce::Colour (0xffc9cbd1) : juce::Colour (0xff040508); juce::ColourGradient cg (bg.withAlpha (0.0f), 0, FH - 270, bg.withAlpha (.97f * al), 0, FH - 60, false); cg.addColour (.55, bg.withAlpha (.80f * al)); g.setGradientFill (cg); g.fillRect (0.0f, FH - 270, FW, 270.0f); g.setColour (look::ink (dy).withAlpha (al)); const bool two = e.u[0] != 0; g.setFont (look::serif (64)); g.drawText (e.t, juce::Rectangle<float> (0, FH - (two ? 176.0f : 140.0f), FW, 80), juce::Justification::centred); g.setFont (look::serif (32)); g.setColour (look::ink (dy).withAlpha (al * .8f)); g.drawText (e.u, juce::Rectangle<float> (0, FH - 92, FW, 40), juce::Justification::centred); }
            if (b > 31.6) { const float al = ez ((b - 31.6) / .9); g.setColour (juce::Colour (0xff050609).withAlpha (al)); g.fillAll(); static const auto face = juce::ImageCache::getFromMemory (ArchiveData::face_night_jpg, ArchiveData::face_night_jpgSize); static const auto lg = [] { auto a = face.getClippedImage ({ 40, 30, 380, 118 }).createCopy(); juce::Image o (juce::Image::ARGB, 380, 118, true); for (int y = 0; y < 118; ++y) for (int x = 0; x < 380; ++x) o.setPixelAt (x, y, juce::Colour (0xfff4f6ff).withAlpha (juce::jlimit (0.0f, 1.0f, (a.getPixelAt (x, y).getBrightness() - .42f) * 2.2f))); return o; }(); const float zz = 2.35f; g.setOpacity (al * ez ((33.6 - b) / .4)); g.drawImage (lg, juce::Rectangle<float> (FW / 2 - 190 * zz, 380, 380 * zz, 118 * zz)); g.setColour (look::ink (false).withAlpha (al * .85f * ez ((33.6 - b) / .4))); g.setFont (look::serif (40)); g.drawText ("found, engraved, forgotten", juce::Rectangle<float> (0, 690, FW, 60), juce::Justification::centred); }
            if (b < .5) { g.setColour (juce::Colours::black.withAlpha (1 - ez (b / .5))); g.fillAll(); }
        }
        if (only >= 0) { save (frame, dir.getChildFile ("still_" + juce::String (only) + ".jpg")); return 0; }
        juce::Image::BitmapData d (frame, juce::Image::BitmapData::readOnly); for (int j = 0; j < (int) FH; ++j) { for (int i = 0; i < (int) FW; ++i) { const auto* q = (const juce::PixelRGB*) d.getPixelPointer (i, j); row[(size_t) i * 3] = (char) q->getRed(); row[(size_t) i * 3 + 1] = (char) q->getGreen(); row[(size_t) i * 3 + 2] = (char) q->getBlue(); } std::fwrite (row.data(), 1, row.size(), raw); }
    }
    wav (dir.getChildFile ("archive.wav"), s.L, s.R); return 0;
}
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; const juce::String what (argc > 1 ? argv[1] : "shots"); const auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 2 ? argv[2] : "shots"); look::clock() = [] { return t; };
    if (what == "test")
    {
        int bad = 0; auto ok = [&bad] (bool c, const char* m) { std::printf ("%s  %s\n", c ? "ok  " : "FAIL", m); if (! c) ++bad; }; Stage s (512); auto& p = s.p; auto v = [&p] (int i) { return p.value (i); };
        s.mouse (1115, 525, 1115, 525); ok (std::abs (v (id::decay) - 86.25f) < 1, "click on the line of light sets the decay"); s.mouse (680, 676, 680, 806); ok (v (id::decay) < 60, "drag the big dial down");
        s.mouse (261 + 175, 731, 261 + 175, 731); s.settle(); s.run (4); ok (s.ed->find.turn == 0, "FIND rests when nothing is dug up"); s.p.set (id::source, 1); s.settle(); s.run (4); ok (s.ed->find.turn == 0, "also after the source changed"); s.mouse (355, 778, 355, 778); ok (juce::roundToInt (v (id::source)) == 3, "music box chosen"); s.settle(); ok (p.find()->spec.source == 3, "the find is played on the music box");
        const int before = juce::roundToInt (v (id::find)); s.mouse (92, 625, 92, 625); s.settle(); ok (juce::roundToInt (v (id::find)) != before && p.find()->spec.seed == juce::roundToInt (v (id::find)), "FIND digs up another one"); s.run (.5); ok (p.level.load() > .01f, "and plays it"); s.mouse (92, 787, 92, 787); s.run (2.5); ok (p.engine.uiPlace.load() < 0, "STOP stops it");
        s.mouse (300, 290, 300, 290, false); s.run (.2); ok (p.engine.uiPieces.load() == 2u, "a click on the engraving plays piece II"); s.at (300, 290)->mouseUp (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), {}, {}, 0, 0, 0, 0, 0, s.ed.get(), s.ed.get(), {}, {}, {}, 1, false)); s.run (1.5); ok (p.engine.uiPieces.load() == 0u, "and lets go");
        s.m.addEvent (juce::MidiMessage::noteOn (1, 47, 1.0f), 0); s.run (.1); ok (p.engine.uiPieces.load() == 8u, "pad 47 plays piece IV backwards"); s.m.addEvent (juce::MidiMessage::noteOff (1, 47), 0); s.run (1.5);
        s.mouse (1333, 27, 1333, 27); s.run (.8); ok (s.ed->isDay() && s.ed->dayMix == 1, "day"); s.mouse (1333, 27, 1333, 27); s.run (.8); ok (! s.ed->isDay() && s.ed->dayMix == 0, "night");
        s.mouse (1270, 27, 1270, 27); ok (s.ed->shelf.isVisible(), "the shelf opens"); { s.mouse (300, 160, 300, 160); pump (20); } ok (! s.ed->shelf.isVisible(), "a find is taken from it"); s.settle();
        const auto f = p.exportWav (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("archive_test")); { juce::AudioFormatManager am; am.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> r (am.createReaderFor (f)); ok (r != nullptr && r->lengthInSamples == p.find()->len, ("export is one exact loop: " + f.getFileName()).toRawUTF8()); if (r) { juce::AudioBuffer<float> b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true); ok (b.getMagnitude (0, b.getNumSamples()) > .1f && std::abs (b.getSample (0, 0) - b.getSample (0, b.getNumSamples() - 1)) < .15f, "it is loud enough and closes on itself"); } } f.deleteFile();
        std::set<juce::String> names; for (auto& e : p.entries()) if (e.factory >= 0) names.insert (e.name); ok ((int) names.size() == (int) archive::shelf().size(), "48 names, none twice");
        juce::MemoryBlock st; p.set (id::decay, 71); p.getStateInformation (st); p.setCurrentProgram (4); p.setStateInformation (st.getData(), (int) st.getSize()); ok (std::abs (v (id::decay) - 71) < .1f, "state comes back"); s.settle(); s.run (3);
        auto ms = [] (std::function<void()> q, int n) { const auto a = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < n; ++i) q(); return (juce::Time::getMillisecondCounterHiRes() - a) / n; }; juce::Image im (juce::Image::ARGB, kW, kH, true);
        const double whole = ms ([&] { s.shot(); }, 10); float d = .2f; const double turn = ms ([&] { d += .01f; s.ed->plate.art.update (d, 1, -1, 0, false); }, 20); float l = .1f; const double move = ms ([&] { l += .005f; s.ed->plate.art.update (d, 1, l, .5f, false); }, 40); const auto f0 = p.find(); const double grow = ms ([&] { Plant::grow (*f0); }, 3); std::printf ("whole panel %.1f ms, decay turned %.1f ms, light moved %.1f ms, growing %.0f ms\n", whole, turn, move, grow);
        std::printf (bad ? "%d FAILED\n" : "ALL PASSED\n", bad); return bad ? 1 : 0;
    }
    dir.createDirectory();
    if (what == "shots")
    {
        Stage s; s.run (3.2); s.p.setPreview (true); s.run (10.6); save (s.shot(), dir.getChildFile ("night.jpg")); s.ed->setDay (true); s.run (1); save (s.shot(), dir.getChildFile ("day.jpg")); s.ed->showShelf (true); s.run (.1); save (s.shot(), dir.getChildFile ("shelf_day.jpg")); s.ed->setDay (false); s.run (1); save (s.shot(), dir.getChildFile ("shelf.jpg")); s.ed->showShelf (false);
        for (int i : { 5, 16, 27, 33 }) { s.p.setCurrentProgram (i); s.settle(); s.run (4); save (s.shot(), dir.getChildFile ("find" + juce::String (i) + ".jpg")); } return 0;
    }
    if (what == "film") return film (dir);
    return 0;
}
