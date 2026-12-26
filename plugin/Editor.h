#pragma once
#include "Processor.h"
#include "Art.h"

/** What is struck. Click on it; or press, draw the beater back, and let go. */
class Bench : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Bench (LampProcessor&); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { near = false; repaint(); }
    /** Where on the thing a point is, round and edge; false if it is off it. And the other way about. */
    bool find (juce::Point<float>, float& round, float& edge) const; juce::Point<float> spot (float round, float edge) const;
    void look(); float moving() const { return swing; } bool drawn() const { return held; } int percent() const { return juce::roundToInt (force() * 100); }
    static constexpr float top = 44, middle = 137, across = 270, most = 110;
private:
    int kind() const { return (int) processor.state.getRawParameterValue ("thing")->load(); } int beater() const { return (int) processor.state.getRawParameterValue ("beater")->load(); } float force() const { return back < 5 ? 0.7f : juce::jlimit (0.1f, 1.0f, back / most); } void outline (juce::Graphics&) const;
    LampProcessor& processor; art::Backdrop picture; bool held = false, near = false; float round = 0, edge = 0.9f, back = 0, swing = 0, shake = 0, blow = 0; int shown = -1, stick = -1, seen = 0;
};

/** One of the eight stores: a card with a small picture of its sound. */
class Card : public juce::Component, public juce::SettableTooltipClient
{
public:
    Card (LampProcessor&, int); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void refresh();
    void choose (int);              // 1 keep, 2 clear, 3 use and play
private: LampProcessor& processor; const int index;
};

/** Drag it out of the window to take the sound along as a WAV file. */
class Handle : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override { dragging = false; } std::function<juce::File()> make;
private: bool dragging = false;
};

class Tag : public juce::Button
{
public:
    explicit Tag (const juce::String& t, bool onPaper = false) : juce::Button (t), paper (onPaper) { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void paintButton (juce::Graphics&, bool, bool) override;
private: const bool paper;
};

/** Words that open a page in the web browser. */
class Link : public juce::Button
{
public:
    Link (const juce::String& words, const juce::String& page) : juce::Button (words), address (page) { setTooltip (page); setMouseCursor (juce::MouseCursor::PointingHandCursor); onClick = [this] { address.launchInDefaultBrowser(); }; }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto f = art::face (12, false, true); const auto r = getLocalBounds().toFloat().reduced (2, 0); g.setFont (f); g.setColour (over ? art::red : juce::Colour (0xff1f5a60)); g.drawText (getButtonText(), r, juce::Justification::centredLeft, true);
        g.fillRect (r.getX(), r.getCentreY() + 8, juce::jmin (r.getWidth(), juce::GlyphArrangement::getStringWidth (f, getButtonText())), 0.8f); if (hasKeyboardFocus (true)) { g.setColour (art::red); g.drawRect (getLocalBounds(), 1); }
    }
    const juce::URL address;
};

class About : public juce::Component
{
public:
    About(); void show(); void close() { setVisible (false); } void paint (juce::Graphics&) override; void resized() override; bool keyPressed (const juce::KeyPress&) override;
    void mouseDown (const juce::MouseEvent& e) override { if (! card().contains (e.position)) close(); } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override {}
    Tag done { "Close", true }; juce::OwnedArray<Link> links;
private: juce::Rectangle<float> card() const { return getLocalBounds().toFloat().withSizeKeepingCentre (660, 500); } float source (int i) const { return card().getY() + 262 + 46 * (float) i; }
};

class LampEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    static constexpr int width = 1100, height = 790;
    explicit LampEditor (LampProcessor&); ~LampEditor() override { setLookAndFeel (nullptr); } void paint (juce::Graphics&) override; void resized() override; void timerCallback() override;
    /** The PDF: inside the plugin's own folder, or beside the program that runs alone. A program is given to test this. */
    static juce::File manualFor (const juce::File& program);
    Bench bench; juce::OwnedArray<Card> cards; Tag help { "Help" }, about { "About" }; About card;
private:
    using State = juce::AudioProcessorValueTreeState;
    struct Control { std::unique_ptr<juce::Component> part; juce::String label; std::unique_ptr<State::SliderAttachment> slider; std::unique_ptr<State::ButtonAttachment> button; std::unique_ptr<State::ComboBoxAttachment> box; };
    struct Group { juce::String title; juce::Rectangle<int> area; }; std::vector<Group> groups; std::vector<Control> controls;
    void knob (int x, int y, const char* id, const char* label, const char* tip); void lever (int x, int y, int w, const char* id, const char* label, const char* tip); void choice (int x, int y, int w, const char* id, const char* label, const char* tip); void fader (int); void common (juce::Component&, juce::SettableTooltipClient&, const char* id, const char* tip);
    void openManual(); void save(); juce::File inDocuments() const;
    LampProcessor& processor; art::Look style; art::Backdrop backdrop; juce::Component content; juce::ComboBox presets; juce::TextButton again { "Play again" }, keeper { "Keep this sound" }, saver { "Save as WAV..." }; Handle handle; std::unique_ptr<juce::FileChooser> chooser; juce::TooltipWindow tips { this, 700 }; int seen = -1, bar = -1; juce::String said, pitches; std::array<juce::String, 12> hertz; std::array<float, 12> glow {}; static float slot (int i) { return 572 + 43.6f * (float) i; }
};
