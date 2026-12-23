#include "Processor.h"
#include "Editor.h"
namespace archive
{
const std::vector<ShelfItem>& shelf()
{
    static const std::vector<ShelfItem> s {
#include "Shelf.inc"
    };
    return s;
}
juce::String yearsText (float v)
{
    if (v < 2.5f) return "today"; if (v > 97.5f) return "forgotten";
    static const float x[] { 0, 18, 37, 62, 82, 97.5f }, y[] { 0, 1, 10, 50, 100, 200 }; int i = 0; while (i < 4 && v > x[i + 1]) ++i;
    const float a = y[i] + (y[i + 1] - y[i]) * (v - x[i]) / (x[i + 1] - x[i]); if (a < 0.96f) { const int m = juce::jlimit (1, 11, juce::roundToInt (a * 12)); return juce::String (m) + (m == 1 ? " month" : " months"); }
    const int n = juce::roundToInt (a); return juce::String (n) + (n == 1 ? " year" : " years");
}
juce::String formatValue (const ParamDef& d, float v)
{
    switch (d.unit) { case Unit::years: return yearsText (v); case Unit::percent: return juce::String (juce::roundToInt (v)) + "%"; case Unit::db: return v <= d.min + 0.05f ? juce::String ("-inf") : (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB"; case Unit::ms: return v >= 1000 ? juce::String (v / 1000, 2) + " s" : juce::String (juce::roundToInt (v)) + " ms"; default: return juce::String (juce::roundToInt (v)); }
}
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (const auto& d : paramDefs())
    {
        const juce::ParameterID pid (d.id, 1);
        if (d.unit == Unit::choice) l.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, juce::StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
        else if (d.unit == Unit::toggle) l.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
        else if (d.unit == Unit::number) l.add (std::make_unique<juce::AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def, juce::AudioParameterIntAttributes().withAutomatable (false)));
        else { juce::NormalisableRange<float> r (d.min, d.max); if (d.unit == Unit::ms) r.setSkewForCentre (300); if (d.unit == Unit::db) r.setSkewForCentre (-9);
               l.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, r, d.def, juce::AudioParameterFloatAttributes().withStringFromValueFunction ([&d] (float v, int) { return formatValue (d, v); }).withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); }))); }
    }
    return l;
}
Processor::Processor() : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)), Thread ("ARCHIVE digger"), apvts (*this, nullptr, "ARCHIVE", layout())
{
    for (int i = 0; i < id::count; ++i) raw[(size_t) i] = apvts.getRawParameterValue (paramDefs()[(size_t) i].id);
}
Processor::~Processor() { abort = true; stopThread (4000); }
void Processor::set (int i, float v) { if (auto* p = apvts.getParameter (paramDefs()[(size_t) i].id)) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); } }

// ------------------------------------------------------------ digging
Spec Processor::wanted() const
{
    Spec s; s.seed = juce::roundToInt (value (id::find)); s.source = juce::roundToInt (value (id::source)); s.key = juce::roundToInt (value (id::key)) - 1; s.bars = value (id::bars) > 0.5f ? 8 : 4;
    if (value (id::tempo) > 0.5f) if (double b = songTempo.load(); b > 20) { while (b > 112) b *= 0.5; while (b < 56) b *= 2; s.bpm = b; }    // fast songs get a find in half time
    return s;
}
void Processor::publish (std::shared_ptr<Find> f)
{
    if (f == nullptr) return; const juce::ScopedLock al (aliveLock); alive.push_back (f); { const juce::SpinLock::ScopedLockType l (lock); latest = f; }
    alive.erase (std::remove_if (alive.begin(), alive.end(), [] (const FindPtr& p) { return p.use_count() == 1; }), alive.end());     // nobody else holds it
}
void Processor::run()
{
    Spec seen = wanted(); juce::uint32 since = juce::Time::getMillisecondCounter();
    while (! threadShouldExit())
    {
        const auto w = wanted(); const double r = rate.load(); if (! (w == seen)) { seen = w; since = juce::Time::getMillisecondCounter(); }
        const auto now = find(); const bool stale = r > 0 && (now == nullptr || ! (now->spec == w) || now->sr != r);
        if (stale && juce::Time::getMillisecondCounter() - since > 50) { busy = true; auto f = makeFind (w, r, &abort); if (threadShouldExit()) return; publish (f); busy = false; sendChangeMessage(); }
        else wait (stale ? 12 : 30);
    }
}
void Processor::prepareToPlay (double sr, int block)
{
    engine.prepare (sr); scratch.setSize (2, juce::jmax (16, block)); rate = sr;
    if (auto f = find(); f == nullptr || f->sr != sr || ! (f->spec == wanted())) { publish (makeFind (wanted(), sr)); sendChangeMessage(); }
    engine.setFind (find()); lastPreview = false; lastTouched = -1; if (! isThreadRunning()) startThread (juce::Thread::Priority::background);
}
void Processor::digUp()
{
    auto& r = juce::Random::getSystemRandom(); int n = r.nextInt (10000); if (n == juce::roundToInt (value (id::find))) n = (n + 1) % 10000;
    set (id::find, (float) n); preview = true;
}
void Processor::setPreview (bool on) { preview = on; }

// ------------------------------------------------------------ audio
Ages Processor::ages() const { auto v = [this] (int i) { return value (i) * 0.01f; }; return { v (id::decay), v (id::tape), v (id::copies), v (id::dust), v (id::gaps), v (id::bleach), v (id::warp), v (id::room), v (id::mix) }; }
void Processor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (scratch.getNumSamples() < n) scratch.setSize (2, n, false, false, true);
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) songTempo = *b;
    if (isNonRealtime()) for (int k = 0; k < 600; ++k) { const auto f = find(); if (f != nullptr && f->spec == wanted()) break; juce::Thread::sleep (10); }     // a bounce waits for the right find
    if (const juce::SpinLock::ScopedTryLockType l (lock); l.isLocked() && latest != nullptr && latest != engine.current()) { engine.setFind (latest); if (preview.load()) { engine.noteOn (Engine::kRoot, 0.9f); lastPreview = true; } }
    engine.ages = ages(); const float db = value (id::level); engine.level = db <= -47.9f ? 0.0f : juce::Decibels::decibelsToGain (db); engine.release = value (id::release) * 0.001f; engine.loop = value (id::loop) > 0.5f;
    if (const bool p = preview.load(); p != lastPreview) { lastPreview = p; if (p) engine.noteOn (Engine::kRoot, 0.9f); else engine.noteOff (Engine::kRoot); }
    if (const int t = touched.load(); t != lastTouched) { if (lastTouched >= 0) engine.noteOff (Engine::kPadLow + lastTouched); if (t >= 0) engine.noteOn (Engine::kPadLow + t, 0.95f); lastTouched = t; }
    auto* L = scratch.getWritePointer (0); auto* R = scratch.getWritePointer (1); int at = 0;
    for (const auto meta : midi)
    {
        const int t = juce::jlimit (at, n, meta.samplePosition); if (t > at) { engine.render (L + at, R + at, t - at); at = t; } const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn (m.getNoteNumber(), m.getFloatVelocity()); else if (m.isNoteOff()) engine.noteOff (m.getNoteNumber()); else if (m.isPitchWheel()) engine.bend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2);
        else if (m.isSustainPedalOn()) engine.setSustain (true); else if (m.isSustainPedalOff()) engine.setSustain (false); else if (m.isAllNotesOff()) engine.allOff(); else if (m.isAllSoundOff()) engine.panic();
    }
    if (at < n) engine.render (L + at, R + at, n - at); midi.clear(); float pk = 0; for (int i = 0; i < n; ++i) pk = juce::jmax (pk, std::abs (L[i]), std::abs (R[i]));
    level.store (juce::jmax (pk, level.load() * std::exp (-(float) n / (0.20f * (float) getSampleRate()))));
    if (buf.getNumChannels() == 1) { buf.copyFrom (0, 0, L, n, 0.5f); buf.addFrom (0, 0, R, n, 0.5f); } else for (int c = 0; c < buf.getNumChannels(); ++c) if (c < 2) buf.copyFrom (c, 0, c ? R : L, n); else buf.clear (c, 0, n);
}

// ------------------------------------------------------------ shelf, state, files
juce::String Processor::title() const { return titleOf (juce::roundToInt (value (id::find)), juce::roundToInt (value (id::source))).first; }
juce::String Processor::subtitle() const { return titleOf (juce::roundToInt (value (id::find)), juce::roundToInt (value (id::source))).second; }
const juce::String Processor::getProgramName (int i) { return juce::isPositiveAndBelow (i, getNumPrograms()) ? juce::String (titleOf (shelf()[(size_t) i].seed, shelf()[(size_t) i].source).first) : juce::String(); }
void Processor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, getNumPrograms())) return; program = i; const auto& s = shelf()[(size_t) i];
    for (int k = 0; k < id::count; ++k) if (k != id::level && k != id::key && k != id::tempo && k != id::bars) set (k, k < 8 ? (float) s.v[(size_t) k] : k == id::find ? (float) s.seed : k == id::source ? (float) s.source : paramDefs()[(size_t) k].def);
    for (int k : { (int) id::key, (int) id::tempo, (int) id::bars }) set (k, value (k));      // unchanged, but the host may hold an unrounded copy
    sendChangeMessage();
}
std::vector<Processor::Entry> Processor::entries() const
{
    std::vector<Entry> e; int k = 0; for (auto& s : shelf()) { const auto t = titleOf (s.seed, s.source); e.push_back ({ t.first, t.second, s.source, s.seed, k++, {} }); }
    auto files = folder ("Shelf").findChildFiles (juce::File::findFiles, false, "*.archive"); files.sort();
    for (auto& f : files) if (auto x = juce::XmlDocument::parse (f)) { int sd = 417, so = 0; for (auto c : juce::ValueTree::fromXml (*x)) { if (c["id"].toString() == "find") sd = juce::roundToInt ((float) c["value"]); if (c["id"].toString() == "source") so = juce::roundToInt ((float) c["value"]); } const auto t = titleOf (sd, so); e.push_back ({ t.first, t.second, so, sd, -1, f }); }
    return e;
}
void Processor::take (const Entry& e)
{
    if (e.factory >= 0) { setCurrentProgram (e.factory); updateHostDisplay (ChangeDetails().withProgramChanged (true)); return; }
    if (auto x = juce::XmlDocument::parse (e.file)) for (auto c : juce::ValueTree::fromXml (*x)) for (int i = 0; i < id::count; ++i) if (c["id"].toString() == paramDefs()[(size_t) i].id && i != id::level) set (i, (float) c["value"]);
    sendChangeMessage();
}
static juce::String shelfName (int seed, const juce::String& t) { return juce::File::createLegalFileName (juce::String (seed).paddedLeft ('0', 4) + " " + t) + ".archive"; }
bool Processor::keep() { const auto dir = folder ("Shelf"); if (! dir.createDirectory()) return false; auto x = apvts.copyState().createXml(); const bool ok = x != nullptr && x->writeTo (dir.getChildFile (shelfName (juce::roundToInt (value (id::find)), title()))); sendChangeMessage(); return ok; }
bool Processor::isKept() const { return folder ("Shelf").getChildFile (shelfName (juce::roundToInt (value (id::find)), title())).existsAsFile(); }
juce::File Processor::exportWav (const juce::File& dir)
{
    const auto f = find(); if (f == nullptr || ! dir.createDirectory()) return {};
    Engine e; e.prepare (f->sr); e.setFind (f); e.ages = ages(); e.loop = true; const int n = f->len; juce::AudioBuffer<float> b (2, n * 2); e.noteOn (Engine::kRoot, 1);
    for (int i = 0; i < n * 2; i += 512) e.render (b.getWritePointer (0) + i, b.getWritePointer (1) + i, juce::jmin (512, n * 2 - i));      // the second time round already carries the tail of the first
    const auto file = dir.getChildFile (juce::File::createLegalFileName (juce::String (titleOf (f->spec.seed, f->spec.source).first) + " " + juce::String (f->keyName()).replace ("#", " sharp") + " " + juce::String (f->score.bpm, 0) + "bpm.wav")); file.deleteFile();
    if (auto os = file.createOutputStream()) { juce::WavAudioFormat w; if (std::unique_ptr<juce::AudioFormatWriter> wr (w.createWriterFor (os.get(), f->sr, 2, 24, {}, 0)); wr != nullptr) { os.release(); wr->writeFromAudioSampleBuffer (b, n, n); return file; } }
    return {};
}
void Processor::getStateInformation (juce::MemoryBlock& m) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, m); }
void Processor::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n); x != nullptr && x->hasTagName (apvts.state.getType())) { apvts.replaceState (juce::ValueTree::fromXml (*x)); sendChangeMessage(); } }
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace archive
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new archive::Processor(); }
