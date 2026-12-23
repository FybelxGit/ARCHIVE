#pragma once
#include "Processor.h"
#include "Engraving.h"
namespace archive
{
constexpr int kW = 1360, kH = 850; constexpr float kLine = 525.0f;
namespace look
{
juce::Font serif (float h); juce::Font sans (float h, float track = 0.12f);
/** time in seconds; the film tool puts its own clock here */
std::function<double()>& clock();
inline juce::Colour ink (bool day) { return day ? juce::Colour (0xff121318) : juce::Colour (0xfff4f6ff); }
void needle (juce::Graphics&, juce::Point<float> a, juce::Point<float> b, float w);
juce::Path seal (int source);         // unit circle
}
class Look : public juce::LookAndFeel_V4
{
public:
    Look(); bool day = false; void colours();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int, int) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
    juce::Font getPopupMenuFont() override { return look::serif (17); }
};
class Editor;
/** the piece of the panel a control stands on; asks the editor for the light of the day */
class Part : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Part (Editor& e) : ed (e) {} Editor& ed; bool day() const; juce::Colour ink (float a = 1) const { return look::ink (day()).withAlpha (a); }
    void mouseEnter (const juce::MouseEvent&) override { over = true; repaint(); } void mouseExit (const juce::MouseEvent&) override { over = false; repaint(); } bool over = false;
};
class Dial : public Part, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater
{
public:
    Dial (Editor&, int param, float r); ~Dial() override; void paint (juce::Graphics&) override; bool hitTest (int, int) override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseDoubleClick (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    const int index; const float r;
private:
    void parameterValueChanged (int, float) override { triggerAsyncUpdate(); } void parameterGestureChanged (int, bool) override {} void handleAsyncUpdate() override; juce::RangedAudioParameter& p; float from = 0; bool held = false; double shown = -9;
};
/** a round button */
class Round : public Part { public: Round (Editor& e, float radius, bool upright, float size) : Part (e), r (radius), up (upright), z (size) {} void paint (juce::Graphics&) override; bool hitTest (int x, int y) override { return std::hypot ((float) x - (float) getWidth() / 2, (float) y - (float) getHeight() / 2) < r; } void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; juce::String text; std::function<void()> click, drag; float r; bool up; float z, glow = 0, turn = 0; private: bool down = false, dragged = false; };
class Mark : public Part { public: Mark (Editor& e, int s) : Part (e), source (s) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; const int source; };
class Words : public Part { public: Words (Editor& e, bool serif_, float size) : Part (e), serif (serif_), z (size) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; juce::String text; std::function<void()> click; std::function<void (float)> pull; float alpha = 1; bool serif; float z; private: float last = 0; };
class DayNight : public Part { public: using Part::Part; void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; };
/** the line of light: how old the find is */
class TimeLine : public Part { public: explicit TimeLine (Editor&); void paint (juce::Graphics&) override; bool hitTest (int, int y) override { return y > 40 && y < 76; } void mouseDown (const juce::MouseEvent& e) override; void mouseDrag (const juce::MouseEvent& e) override; void mouseUp (const juce::MouseEvent&) override; void update (float decay, float level); private: void draw(); juce::Image img; std::vector<float> brush; float decay = -1, level = 0; int side = -1; };
/** the engraving itself; a click plays the piece under it */
class Plate : public Part { public: explicit Plate (Editor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void tick (double now, double dt); void setPlant (std::shared_ptr<const Plant>); Engraving art; float grown = 0; int seedShown = -1; private: int pieceAt (juce::Point<float>) const; struct Speck { float x, y, vx, vy, life, r; }; std::vector<Speck> specks; float place = -1, glow = 0, flick = 0; unsigned lit = 0; int touched = -1; bool wasDay = false; float lastDecay = -1; juce::Random rnd; };
class Shelf : public Part
{
public:
    explicit Shelf (Editor&); void paint (juce::Graphics&) override; void resized() override; void open(); void mouseDown (const juce::MouseEvent&) override; void refresh();
private:
    struct List : Part { List (Editor& e, Shelf& s) : Part (e), shelf (s) {} void paint (juce::Graphics&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { hot = -1; repaint(); } void mouseUp (const juce::MouseEvent&) override; int at (juce::Point<int>) const; Shelf& shelf; int hot = -1; };
    std::vector<Processor::Entry> all, shown; int filter = -1; juce::Viewport view; List list;
};
class Editor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener, private juce::Thread
{
public:
    explicit Editor (Processor&); ~Editor() override; void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); } void resized() override;
    void tick (double now); bool isDay() const { return day; } void setDay (bool); void showShelf (bool); void menu (int param, juce::Component&); void refresh(); void waitForPlant();
    Processor& p; float dayMix = 0;
    Dial& dial (int i) { return *dials[(size_t) i]; } Round find, again, keep, drag; Plate plate; TimeLine line; Shelf shelf; DayNight sky;
private:
    struct Root : juce::Component { explicit Root (Editor& e) : ed (e) { setOpaque (true); } void paint (juce::Graphics&) override; const juce::Image& face (bool, float); Editor& ed; juce::Image full[2], fit[2]; float fitted[2] { 0, 0 }; };
    void timerCallback() override { tick (look::clock()()); } void changeListenerCallback (juce::ChangeBroadcaster*) override; void run() override;
    Look laf; Root root; std::vector<std::unique_ptr<Dial>> dials; std::vector<std::unique_ptr<Mark>> marks; Words title, number, key, tempo, bars, level, toShelf; juce::TooltipWindow tips { this, 600 };
    bool day = false, waiting = false; double last = 0, keptAt = -9; juce::CriticalSection plantLock; std::shared_ptr<Plant> ready; std::atomic<bool> asked { false }, growing { false }; std::atomic<int> have[3] { { -1 }, { -1 }, { -1 } };
    friend class Plate; friend class Round;
};
} // namespace archive
