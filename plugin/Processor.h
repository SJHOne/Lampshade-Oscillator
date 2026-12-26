#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"

class LampProcessor : public juce::AudioProcessor
{
public:
    LampProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    /** The mouse can start a sound when nothing is playing, so a host must never put it to sleep. */
    double getTailLengthSeconds() const override { return std::numeric_limits<double>::infinity(); }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::StringArray presetNames();
    void usePreset (int);
    static const juce::StringArray& steps();        // lengths of note, for chop and echo
    static double stepBeats (int); static juce::String levelId (int i) { return "level" + juce::String (i + 1); }

    /** From the window: struck, 0 to 1 hard, at the thing's own pitch. */
    void strikeNow (double hard) { lastNote = own; lastHard = (float) hard; asked = (float) hard; }
    static constexpr int own = -1;                  // instead of a key
    static juce::String noteName (int note) { return note < 0 ? juce::String ("Own pitch") : juce::MidiMessage::getMidiNoteName (note, true, true, 3); }
    void playAgain() { asked = lastHard.load(); }

    // Eight stores, each a whole sound with the key it was heard on. From the message thread only.
    static constexpr int stores = 8;
    bool kept (int) const; void keep (int); void recall (int); void clear (int);
    /** What a store sounds like, for its card. */
    juce::String describe (int) const; int storedKind (int) const; float storedPlace (int) const, storedEdge (int) const; int storedNote (int) const;
    /** One strike with the present settings on the last key, left to die away, as a WAV file. */
    bool writeWav (const juce::File&) const;
    juce::AudioBuffer<float> rendered (double rate) const; double holdFor() const;
    std::atomic<int> changes { 0 };

    juce::AudioProcessorValueTreeState state;
    // For the picture.
    lamp::Settings settings (bool still = false) const; std::atomic<float> level { 0 }, hertz { 0 }; std::array<std::atomic<float>, 12> wander {}; std::atomic<int> strikes { 0 }, lastNote { own }; std::atomic<float> lastHard { 0.8f };
private:
    std::array<std::atomic<float>*, 12> levels {}; float value (const char* id) const { return state.getRawParameterValue (id)->load(); }
    std::array<juce::ValueTree, stores> store; float stored (int, const char* id) const;
    lamp::Engine engine; std::atomic<float> asked { -1 }; std::atomic<double> tempo { 120 }; double wheel = 0;
};
