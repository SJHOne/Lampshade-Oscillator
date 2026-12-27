#include "Processor.h"
#include "Editor.h"
using namespace juce;

const StringArray& LampProcessor::steps() { static const StringArray s { "1/32", "1/16 triplet", "1/16", "1/8 triplet", "1/8", "1/8 dotted", "1/4", "1/2" }; return s; }
double LampProcessor::stepBeats (int i) { static const double b[] = { 0.125, 1 / 6.0, 0.25, 1 / 3.0, 0.5, 0.75, 1, 2 }; return b[jlimit (0, 7, i)]; }

static AudioProcessorValueTreeState::ParameterLayout makeParameters()
{
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto number = [&] (const char* id, const char* name, float lo, float hi, float def, const char* unit, int places, float middle = 0)
    {
        NormalisableRange<float> range (lo, hi); if (middle > 0) range.setSkewForCentre (middle);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID (id, 1), name, range, def, AudioParameterFloatAttributes().withLabel (unit).withStringFromValueFunction ([places] (float v, int) { return places > 0 ? String (v, places) : String (roundToInt (v)); })));
    };
    auto toggle = [&] (const char* id, const char* name, bool on) { layout.add (std::make_unique<AudioParameterBool> (ParameterID (id, 1), name, on)); };
    auto choice = [&] (const char* id, const char* name, StringArray of, int def) { layout.add (std::make_unique<AudioParameterChoice> (ParameterID (id, 1), name, of, def)); };
    choice ("thing", "Struck", [] { StringArray n; for (int i = 0; i < lamp::things; ++i) n.add (lamp::thing (i).name); return n; }(), 0); choice ("beater", "Beater", { "Felt", "Rubber", "Wood", "Metal" }, 2);
    number ("round", "Round", 0, 1, 0, "", 2); number ("edge", "Edge", 0, 1, 0.9f, "", 2); number ("pitch", "Pitch", -24, 24, 0, "semitones", 1); number ("ring", "Ring", 0, 10, 5, "", 1); number ("shimmer", "Shimmer", 0, 10, 5, "", 1); number ("knock", "Knock", 0, 10, 5, "", 1); number ("vary", "Vary", 0, 10, 0, "", 1); number ("struck", "Struck Level", 0, 10, 10, "", 1);
    choice ("way", "Notes", { "Copied on tape", "Struck afresh" }, 0); toggle ("release", "Cut At Release", false);
    number ("rebuilt", "Oscillator Level", 0, 10, 0, "", 1); choice ("wave", "Oscillator Wave", { "Sine", "Triangle", "Square" }, 0); number ("oscrise", "Oscillator Rise", 0.01f, 10, 1.5f, "s", 2, 1.5f); number ("oscfall", "Oscillator Fall", 0.01f, 10, 3, "s", 2, 1.5f); number ("drift", "Drift", 0, 10, 5, "", 1); number ("driftspeed", "Drift Speed", 0, 10, 5, "", 1);
    for (int i = 0; i < 12; ++i) number (LampProcessor::levelId (i).toRawUTF8(), ("Oscillator " + String (i + 1)).toRawUTF8(), 0, 10, 5, "", 1);
    toggle ("without", "Without The Strike", false); number ("cut", "Cut", 0, 1000, 80, "ms", 0, 200); number ("rise", "Rise", 1, 5000, 400, "ms", 0, 700); toggle ("over", "Turn Over", false); toggle ("chop", "Chop", false); choice ("choplength", "Chop Length", LampProcessor::steps(), 6);
    toggle ("ringmod", "Ring Modulator", false); choice ("ringway", "Ring Pitch", { "Follows the key", "Fixed" }, 0); number ("ringratio", "Ring Ratio", 0.25f, 4, 1.5f, "", 2, 1.2f); number ("ringhz", "Ring Frequency", 1, 4000, 187, "c/s", 0, 250); number ("ringmuch", "Ring Amount", 0, 10, 10, "", 1);
    toggle ("filter", "Filter", false); number ("lowcut", "Low Cut", 20, 4000, 30, "c/s", 0, 300); number ("highcut", "High Cut", 100, 16000, 8000, "c/s", 0, 1500);
    toggle ("tape", "Tape", false); number ("drive", "Tape Drive", 0, 10, 3, "", 1); number ("wobble", "Wobble", 0, 10, 0, "", 1);
    toggle ("echo", "Echo", false); choice ("echosync", "Echo Step", [] { auto s = LampProcessor::steps(); s.insert (0, "Free"); return s; }(), 0); number ("echotime", "Echo Time", 20, 2000, 390, "ms", 0, 350); number ("again", "Echo Repeats", 0, 10, 4.5f, "", 1); number ("echomuch", "Echo Amount", 0, 10, 4.5f, "", 1);
    toggle ("plate", "Plate", false); number ("platetime", "Plate Length", 0.5f, 12, 4, "s", 1, 4); number ("platemuch", "Plate Amount", 0, 10, 4, "", 1);
    number ("output", "Output", -24, 12, 0, "dB", 1);
    return layout;
}
LampProcessor::LampProcessor() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo())), state (*this, nullptr, "LampshadeOscillator", makeParameters()) { for (int i = 0; i < 12; ++i) { levels[(size_t) i] = state.getRawParameterValue (levelId (i)); wander[(size_t) i] = 1; } }
bool LampProcessor::isBusesLayoutSupported (const BusesLayout& l) const { const auto& s = l.getMainOutputChannelSet(); return l.inputBuses.isEmpty() && (s == AudioChannelSet::mono() || s == AudioChannelSet::stereo()); }
void LampProcessor::prepareToPlay (double sampleRate, int) { engine.prepare (sampleRate); asked = -1; wheel = 0; }

lamp::Settings LampProcessor::settings (bool still) const
{
    static const double hardness[] = { 0.05, 0.35, 0.65, 1.0 };
    lamp::Settings s; auto& p = s.strike; p.kind = (int) value ("thing"); p.hard = hardness[jlimit (0, 3, (int) value ("beater"))]; p.place = value ("round"); p.edge = value ("edge"); p.pitch = std::pow (2.0, value ("pitch") / 12); p.ring = std::pow (2.0, (value ("ring") - 5) / 1.7); p.shimmer = value ("shimmer") <= 5 ? value ("shimmer") / 5 : 1 + (value ("shimmer") - 5) * 0.4; p.knock = value ("knock") <= 5 ? value ("knock") / 5 : 1 + (value ("knock") - 5) * 0.6; p.tape = value ("way") < 0.5f;
    if (value ("without") > 0.5f) { p.cut = value ("cut") / 1000; p.rise = value ("rise") / 1000; }
    s.struck = std::pow (value ("struck") / 10, 2.0); s.rebuilt = std::pow (value ("rebuilt") / 10, 2.0); s.vary = value ("vary") / 10; s.drift = value ("drift") / 10; s.driftSpeed = std::pow (2.0, (value ("driftspeed") - 5) / 1.6);
    s.bank.wave = (int) value ("wave"); s.bank.rise = value ("oscrise"); s.bank.fall = value ("oscfall"); for (int i = 0; i < 12; ++i) { const double v = levels[(size_t) i]->load(); s.bank.level[(size_t) i] = v <= 5 ? std::pow (v / 5, 1.6) : std::pow (10.0, 0.6 * (v - 5) / 5); }
    s.cutAtRelease = value ("release") > 0.5f; s.over = value ("over") > 0.5f; s.bend = still ? 1 : std::pow (2.0, wheel / 12);
    const auto beats = [&] (int i) { return stepBeats (i) * 60 / tempo; }; s.chop = value ("chop") > 0.5f ? beats ((int) value ("choplength")) : 0;
    s.ring = { value ("ringmod") > 0.5f, value ("ringway") < 0.5f, value ("ringhz"), value ("ringratio"), value ("ringmuch") / 10 }; s.filter = { value ("filter") > 0.5f, value ("lowcut"), value ("highcut") };
    if (value ("tape") > 0.5f) { s.drive = jmax (0.001, value ("drive") / 10.0); s.wobble = value ("wobble") / 5; }
    if (value ("echo") > 0.5f) s.echo = value ("echomuch") / 10; const int step = (int) value ("echosync"); s.echoTime = step == 0 ? value ("echotime") / 1000 : beats (step - 1); s.again = value ("again") / 10;
    if (value ("plate") > 0.5f) s.plate = value ("platemuch") / 10; s.plateTime = value ("platetime"); s.output = Decibels::decibelsToGain (value ("output")); return s;
}
/** How long the oscillators stay up when no key says so. */
double LampProcessor::holdFor() const { return value ("oscrise") + 4; }

void LampProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& messages)
{
    ScopedNoDenormals noDenormals; const int total = buffer.getNumSamples(); if (total == 0) return;
    if (auto* h = getPlayHead()) if (const auto p = h->getPosition()) if (const auto b = p->getBpm()) if (*b > 1) tempo = *b;
    auto s = settings(); auto* out = buffer.getWritePointer (0); auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr; auto next = messages.begin();
    if (const float hard = asked.exchange (-1); hard >= 0) { engine.on (lastNote, hard, s, holdFor()); ++strikes; }
    for (int i = 0; i < total; ++i)
    {
        for (; next != messages.end() && (*next).samplePosition <= i; ++next)
        {
            const auto m = (*next).getMessage();
            if (m.isNoteOn()) { engine.on (m.getNoteNumber(), m.getFloatVelocity(), s); lastNote = m.getNoteNumber(); lastHard = m.getFloatVelocity(); ++strikes; } else if (m.isNoteOff()) engine.off (m.getNoteNumber(), s);
            else if (m.isPitchWheel()) { wheel = 2.0 * (m.getPitchWheelValue() - 8192) / 8192; s.bend = std::pow (2.0, wheel / 12); } else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allOff();
        }
        const auto v = engine.next (s); if (right != nullptr) { out[i] = (float) v.left; right[i] = (float) v.right; } else out[i] = (float) ((v.left + v.right) / 2);
    }
    messages.clear(); for (int ch = 2; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, total); for (int i = 0; i < 12; ++i) wander[(size_t) i] = (float) engine.wandering (i);
    level = (float) engine.loudness(); hertz = (float) engine.hertzNow();
}

// Stores.
bool LampProcessor::kept (int i) const { return isPositiveAndBelow (i, (int) stores) && store[(size_t) i].isValid(); }
void LampProcessor::keep (int i)
{
    if (! isPositiveAndBelow (i, (int) stores)) return; ValueTree t ("STORE"); t.setProperty ("place", i, nullptr); t.setProperty ("note", lastNote.load(), nullptr);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (p->getParameterID() != "output") t.setProperty ("p_" + p->getParameterID(), p->convertFrom0to1 (p->getValue()), nullptr);
    store[(size_t) i] = t; ++changes;
}
void LampProcessor::recall (int i)
{
    if (! kept (i)) return; const auto& t = store[(size_t) i]; lastNote = jlimit ((int) own, 127, (int) t["note"]);
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw)) if (const Identifier id ("p_" + p->getParameterID()); t.hasProperty (id)) if (const float v = p->convertTo0to1 ((float) t[id]); std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
}
void LampProcessor::clear (int i) { if (kept (i)) { store[(size_t) i] = {}; ++changes; } }
float LampProcessor::stored (int i, const char* id) const { return kept (i) ? (float) store[(size_t) i].getProperty (Identifier ("p_" + String (id)), 0.0f) : 0; }
int LampProcessor::storedKind (int i) const { return jlimit (0, lamp::things - 1, roundToInt (stored (i, "thing"))); }
float LampProcessor::storedPlace (int i) const { return stored (i, "round"); }
float LampProcessor::storedEdge (int i) const { return stored (i, "edge"); }
int LampProcessor::storedNote (int i) const { return kept (i) ? (int) store[(size_t) i]["note"] : 0; }
String LampProcessor::describe (int i) const
{
    if (! kept (i)) return "Empty"; StringArray s { lamp::thing (storedKind (i)).name }; if (stored (i, "rebuilt") > 0) s.add (stored (i, "struck") > 0 ? "and oscillators" : "oscillators"); for (auto& [id, name] : std::initializer_list<std::pair<const char*, const char*>> { { "without", "without the strike" }, { "over", "turned over" }, { "chop", "chopped" }, { "ringmod", "ring modulator" }, { "filter", "filter" }, { "echo", "echo" }, { "plate", "plate" } }) if (stored (i, id) > 0.5f) s.add (name); return s.joinIntoString (", ");
}
AudioBuffer<float> LampProcessor::rendered (double rate) const
{
    // Until it has died away, echoes and all. The longest gap between echoes is 2 seconds.
    auto e = std::make_unique<lamp::Engine>(); e->prepare (rate); const auto s = settings (true); e->on (lastNote, lastHard, s, holdFor()); const int most = (int) (rate * 30); AudioBuffer<float> y (2, most); int n = 0, quiet = 0; const int patience = s.echo > 0 ? (int) (rate * (s.echoTime + 0.3)) : (int) (rate * (s.plate > 0 ? 0.75 : 0.25)), start = (int) (rate * (s.strike.cut + s.strike.rise + s.bank.rise + 0.5));
    for (; n < most && (n < start || quiet < patience); ++n) { const auto v = e->next (s); y.setSample (0, n, (float) v.left); y.setSample (1, n, (float) v.right); quiet = std::max (std::abs (v.left), std::abs (v.right)) < 0.0003 ? quiet + 1 : 0; if (n >= start && quiet >= patience) break; }
    n = jlimit (1, most, n - jmax (0, quiet - (int) (rate * 0.02))); y.setSize (2, n, true); const int fade = jmin (n, (int) (rate * (n > most - 10 ? 2 : 0.05))); y.applyGainRamp (n - fade, fade, 1, 0); return y;
}
bool LampProcessor::writeWav (const File& f) const
{
    const auto y = rendered (48000); if (! f.getParentDirectory().createDirectory() || ! f.deleteFile()) return false; std::unique_ptr<OutputStream> out = f.createOutputStream(); if (out == nullptr) return false;
    WavAudioFormat wav; auto w = wav.createWriterFor (out, AudioFormatWriterOptions().withSampleRate (48000).withNumChannels (2).withBitsPerSample (24)); return w != nullptr && w->writeFromAudioSampleBuffer (y, 0, y.getNumSamples());
}

void LampProcessor::getStateInformation (MemoryBlock& block)
{
    auto t = state.copyState(); t.setProperty ("lastnote", lastNote.load(), nullptr); for (auto& s : store) if (s.isValid()) t.appendChild (s.createCopy(), nullptr); if (auto xml = t.createXml()) copyXmlToBinary (*xml, block);
}
void LampProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size); if (xml == nullptr || ! xml->hasTagName (state.state.getType())) return; auto t = ValueTree::fromXml (*xml);
    for (auto& s : store) s = {}; for (int i = t.getNumChildren(); --i >= 0;) if (auto c = t.getChild (i); c.hasType ("STORE")) { t.removeChild (i, nullptr); if (const int at = c["place"]; isPositiveAndBelow (at, (int) stores)) store[(size_t) at] = c; }
    lastNote = jlimit ((int) own, 127, (int) t.getProperty ("lastnote", own)); state.replaceState (t); ++changes;
}

// Each lists only what differs from the standard settings, which are the green shade struck with wood. The first ones follow the trials.
struct Preset { const char* name; std::vector<std::pair<const char*, double>> values; };
static const std::vector<Preset>& presets()
{
    static const std::vector<Preset> all {
        { "Green shade, struck", {} }, { "White shade, struck", { { "thing", 1 }, { "round", 0.2 } } }, { "Green shade, soft felt", { { "beater", 0 }, { "plate", 1 }, { "platemuch", 2 } } }, { "White shade, metal bar", { { "thing", 1 }, { "beater", 3 }, { "round", 0.62 }, { "knock", 8 } } },
        { "Without the strike", { { "without", 1 }, { "cut", 250 }, { "rise", 1400 }, { "ring", 5.6 }, { "plate", 1 } } }, { "Turned over", { { "over", 1 }, { "plate", 1 }, { "platemuch", 2.5 } } },
        { "Twelve oscillators", { { "struck", 0 }, { "rebuilt", 10 }, { "drift", 10 }, { "oscrise", 3 }, { "oscfall", 5 }, { "plate", 1 }, { "platetime", 5 } } }, { "Slow notes, without strikes", { { "without", 1 }, { "cut", 50 }, { "rise", 160 }, { "plate", 1 }, { "platetime", 5 }, { "platemuch", 5 } } },
        { "Desert wind", { { "without", 1 }, { "cut", 80 }, { "rise", 300 }, { "struck", 6 }, { "beater", 1 }, { "rebuilt", 8.5 }, { "drift", 9 }, { "oscrise", 3 }, { "oscfall", 6 }, { "plate", 1 }, { "platetime", 6 }, { "platemuch", 5 } } },
        { "Wine glass, turning in the light", { { "thing", 2 }, { "beater", 1 }, { "rebuilt", 7 }, { "drift", 7 }, { "driftspeed", 7 }, { "plate", 1 } } }, { "Milk bottles", { { "thing", 3 }, { "round", 0.17 }, { "vary", 5 }, { "way", 1 } } }, { "Bell, far away", { { "thing", 4 }, { "beater", 0 }, { "without", 1 }, { "cut", 30 }, { "rise", 60 }, { "filter", 1 }, { "highcut", 1800 }, { "plate", 1 }, { "platemuch", 7 } } },
        { "Brake drum", { { "thing", 5 }, { "beater", 3 }, { "tape", 1 }, { "drive", 5 } } }, { "Steel tube", { { "thing", 6 }, { "round", 0.22 }, { "echo", 1 }, { "echosync", 6 } } }, { "Steel sheet, ring modulated", { { "thing", 7 }, { "beater", 1 }, { "ringmod", 1 }, { "ringway", 1 }, { "ringhz", 61 }, { "plate", 1 } } }, { "Bell, melting into oscillators", { { "thing", 4 }, { "beater", 1 }, { "rebuilt", 8 }, { "drift", 6 }, { "oscrise", 2.5 }, { "oscfall", 5 }, { "plate", 1 } } },
        { "Gong", { { "thing", 8 }, { "beater", 1 } } }, { "Great gong, slowed an octave", { { "thing", 8 }, { "beater", 1 }, { "pitch", -12 }, { "plate", 1 }, { "platemuch", 2.5 } } }, { "Cymbal, with a stick", { { "thing", 9 } } }, { "Cymbal, swelling", { { "thing", 9 }, { "beater", 1 }, { "without", 1 }, { "cut", 0 }, { "rise", 2200 }, { "plate", 1 }, { "platemuch", 2 } } }, { "Cymbal, turned over", { { "thing", 9 }, { "over", 1 }, { "plate", 1 }, { "platemuch", 2 } } } };
    return all;
}
StringArray LampProcessor::presetNames() { StringArray n; for (auto& p : presets()) n.add (p.name); return n; }
void LampProcessor::usePreset (int index)
{
    if (! isPositiveAndBelow (index, (int) presets().size())) return;
    for (auto* raw : getParameters()) if (auto* p = dynamic_cast<RangedAudioParameter*> (raw))
    {
        if (p->getParameterID() == "output") continue; float v = p->getDefaultValue(); for (auto& [id, plain] : presets()[(size_t) index].values) if (p->getParameterID() == id) v = p->convertTo0to1 ((float) plain);
        if (std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
    }
}
AudioProcessorEditor* LampProcessor::createEditor() { return new LampEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LampProcessor(); }
