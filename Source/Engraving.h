#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "dsp/Engine.h"
/** The picture of a find: its loudness sets the outline, its number grows the ornament, time eats it from the end.
    Grown once on a thread (Plant); after that a frame is only table look-ups, and only where light moves. */
namespace archive
{
struct Plant
{
    static constexpr int W = 1360, H = 404, Top = 83, X0 = 70, X1 = 1290; static constexpr float S = 1.5f; static constexpr int pw = (int) (W * S), ph = (int) (H * S);
    struct Side { std::vector<juce::uint8> a, b, field, fieldA, shade; };          // metal lit from two sides, hammered ground, shadow
    Side side[2]; std::vector<juce::uint8> metal, grain, birth; std::vector<juce::Point<float>> stem;
    int seed = -1, source = 0; std::array<float, 256> shape {};
    static std::shared_ptr<Plant> grow (const Find&, juce::Thread* = nullptr);
};
class Engraving
{
public:
    void set (std::shared_ptr<const Plant> p) { plant = std::move (p); dirty = true; }
    bool has() const { return plant != nullptr; }
    const Plant* get() const { return plant.get(); }
    /** decay 0..1, grown 0..1, light: place of the playing voice or -1, glow 0..1. Returns what has to be painted again (panel pixels). */
    juce::Rectangle<int> update (float decay, float grown, float light, float glow, bool day);
    void paint (juce::Graphics& g) const { if (plant != nullptr && img.isValid()) g.drawImage (img, juce::Rectangle<float> (0, Plant::Top, Plant::W, Plant::H)); }
private:
    void columns (int x0, int x1);
    std::shared_ptr<const Plant> plant; juce::Image img; bool dirty = true, day = false; float decay = -1, grown = -1, light = -1, glow = 0; int lit0 = 0, lit1 = 0;
};
} // namespace archive
