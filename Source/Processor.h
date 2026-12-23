#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Params.h"
#include "dsp/Engine.h"

namespace archive
{
struct ShelfItem { int seed, source; std::array<int, 8> v; };          // decay, tape, copies, dust, gaps, bleach, warp, room
const std::vector<ShelfItem>& shelf();
juce::String formatValue (const ParamDef&, float);
/** 0..100 on the line of time: "today", "7 months", "10 years", "forgotten" */
juce::String yearsText (float);

class Processor : public juce::AudioProcessor, public juce::ChangeBroadcaster, private juce::Thread
{
public:
    Processor();
    ~Processor() override;
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ARCHIVE"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return (int) shelf().size(); }
    int getCurrentProgram() override { return program.load(); }
    void setCurrentProgram (int i) override;
    const juce::String getProgramName (int i) override;
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- finds
    /** the find that plays now; never null once the plug-in is prepared */
    FindPtr find() const { const juce::SpinLock::ScopedLockType l (lock); return latest; }
    bool digging() const { return busy.load(); }
    void digUp();                                       // a new number
    void setPreview (bool);
    bool previewing() const { return preview.load(); }
    /** plays one piece from the panel, -1 stops it */
    void touchPiece (int piece) { touched = piece; }
    juce::String title() const; juce::String subtitle() const;
    // ---- the shelf: 48 finds that come along, then the user's own (Documents/ARCHIVE/Shelf/*.archive)
    struct Entry { juce::String name, sub; int source, seed, factory; juce::File file; };
    std::vector<Entry> entries() const;
    void take (const Entry&);
    bool keep();
    bool isKept() const;
    void forget (const Entry& e) { e.file.moveToTrash(); sendChangeMessage(); }
    /** writes the find as it sounds now, one clean loop */
    juce::File exportWav (const juce::File& folder);
    static juce::File folder (const char* sub) { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("ARCHIVE").getChildFile (sub); }

    juce::AudioProcessorValueTreeState apvts;
    Engine engine;
    std::atomic<float> level { 0 };
    float value (int i) const { return raw[(size_t) i]->load(); }
    void set (int i, float v);
    Ages ages() const;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    Spec wanted() const;
    void run() override;
    void publish (std::shared_ptr<Find>);
    std::array<std::atomic<float>*, id::count> raw {};
    juce::SpinLock lock; FindPtr latest; std::vector<FindPtr> alive; juce::CriticalSection aliveLock;
    std::atomic<double> rate { 0 }, songTempo { 0 }; std::atomic<bool> busy { false }, preview { false }, abort { false }; std::atomic<int> program { 0 }, touched { -1 };
    int lastTouched = -1; bool lastPreview = false; juce::AudioBuffer<float> scratch;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace archive
