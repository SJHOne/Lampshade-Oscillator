#include "Editor.h"
using namespace juce;

// What is struck.
static float radius (int kind) { return kind == 2 ? 92.0f : kind == 3 ? 101.0f : 118.0f; }
Bench::Bench (LampProcessor& p) : processor (p) { setTooltip ("Click to strike it. Where you strike changes the balance of its tones. For a softer or harder blow, press, draw the beater back a little or a lot, and let go"); setTitle ("What is struck"); }
bool Bench::find (Point<float> at, float& r, float& e) const
{
    const auto d = at - Point<float> (across, middle); const auto shape = lamp::thing (kind()).shape;
    if (shape == lamp::Shape::tube) { r = jlimit (0.0f, 1.0f, (d.x + 220) / 440); e = jlimit (0.0f, 1.0f, (d.y + 20) / 40); return std::abs (d.x) < 224 && std::abs (d.y) < 27; }
    if (shape == lamp::Shape::sheet) { r = jlimit (0.0f, 1.0f, (d.x + 180) / 360); e = jlimit (0.0f, 1.0f, (d.y + 105) / 210); return std::abs (d.x) < 184 && std::abs (d.y) < 109; }
    const float turn = std::atan2 (d.y, d.x) / MathConstants<float>::twoPi - 1 / 12.0f; r = turn - std::floor (turn); const float far = d.getDistanceFromOrigin() / radius (kind()); e = jmin (1.0f, far); return far < 1.05f;
}
Point<float> Bench::spot (float r, float e) const
{
    const auto shape = lamp::thing (kind()).shape; if (shape == lamp::Shape::tube) return { across - 220 + 440 * r, middle - 20 + 40 * e }; if (shape == lamp::Shape::sheet) return { across - 180 + 360 * r, middle - 105 + 210 * e };
    const float a = (r + 1 / 12.0f) * MathConstants<float>::twoPi; return { across + radius (kind()) * e * std::cos (a), middle + radius (kind()) * e * std::sin (a) };
}
void Bench::look()
{
    const float was = swing, r = round, e = edge; swing = jmin (1.0f, processor.level * 2.2f); if (swing < 0.004f) swing = 0; shake += 0.5f; if (const int n = processor.strikes; n != seen) { seen = n; blow = 1; } const bool striking = blow > 0; blow = jmax (0.0f, blow - 0.12f);
    if (! held) { round = processor.state.getRawParameterValue ("round")->load(); edge = processor.state.getRawParameterValue ("edge")->load(); }
    if (held || striking || was > 0 || swing > 0 || std::abs (r - round) + std::abs (e - edge) > 1e-4f || shown != kind() || stick != beater()) { shown = kind(); stick = beater(); repaint (0, 0, 540, getHeight()); }
}
void Bench::mouseMove (const MouseEvent& e) { float r, d; const bool n = find (e.position, r, d); setMouseCursor (n ? MouseCursor::PointingHandCursor : MouseCursor::NormalCursor); near = n; }
void Bench::mouseDown (const MouseEvent& e) { float r, d; if (e.mods.isPopupMenu() || ! find (e.position, r, d)) return; held = true; round = r; edge = d; back = 0; repaint(); }
void Bench::mouseDrag (const MouseEvent& e) { if (! held) return; back = e.getDistanceFromDragStart() < 5 ? 0.0f : jmin (most, (float) e.getDistanceFromDragStart()); repaint(); }
void Bench::mouseUp (const MouseEvent&)
{
    if (! held) return; held = false; for (auto [id, v] : { std::pair<const char*, float> { "round", round }, { "edge", edge } }) { auto* p = processor.state.getParameter (id); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
    const float f = force(); back = 0; processor.strikeNow (f); repaint();
}
void Bench::outline (Graphics& g) const
{
    // The bending of the strongest tones, drawn slow enough to see, and far too big.
    if (swing <= 0) return; g.setColour (Colour (0xfffff6dc).withAlpha (0.25f + 0.5f * swing)); const auto shape = lamp::thing (kind()).shape; const float pi = MathConstants<float>::pi;
    for (int k = 0; k < 2; ++k)
    {
        Path p; const float w = (k == 0 ? 7.0f : 4.0f) * swing * std::sin (shake * (k == 0 ? 1 : 1.7f)); const int n = k + 3;
        if (lamp::circular (shape)) { const float turned = (round + 1 / 12.0f) * 2 * pi; for (int i = 0; i < 180; ++i) { const float a = (float) i * pi / 90, r = radius (kind()) + 5 + w * std::cos ((float) n * (a - turned)); const Point<float> q (across + r * std::cos (a), middle + r * std::sin (a)); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } p.closeSubPath(); }
        else { const bool tube = shape == lamp::Shape::tube; const float half = tube ? 220.0f : 180.0f, high = tube ? 27.0f : 111.0f; for (float s : { -1.0f, 1.0f }) for (int i = 0; i <= 60; ++i) { const float t = (float) i / 60; const Point<float> q (across - half + 2 * half * t, middle + s * high + w * std::cos ((float) (k + 2) * pi * t)); if (i == 0) p.startNewSubPath (q); else p.lineTo (q); } }
        g.strokePath (p, PathStrokeType (k == 0 ? 1.6f : 1.0f));
    }
}
void Bench::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::mediumResamplingQuality); picture.draw (g, kind() + 1); outline (g);
    // The beater rests a little above the place. The keys strike there too.
    const auto at = spot (round, edge); const float away = held ? 16 + back * 0.8f : 16 * (1 - blow * blow), a = degreesToRadians (35.0f); const Point<float> head (at.x + away * std::cos (a), at.y + away * std::sin (a));
    g.setColour (Colours::white.withAlpha (near || held ? 0.95f : 0.7f)); g.drawEllipse (Rectangle<float> (9, 9).withCentre (at), 1.6f); { Graphics::ScopedSaveState keep (g); g.reduceClipRegion (0, 0, 540, getHeight()); g.setOpacity (1); g.drawImage (art::beater (beater()), Rectangle<float> (400, 400).withCentre (head)); }
}

// The cards.
Card::Card (LampProcessor& p, int i) : processor (p), index (i) { setMouseCursor (MouseCursor::PointingHandCursor); setRepaintsOnMouseActivity (true); refresh(); }
void Card::refresh() { setTitle ("Store " + String (index + 1) + ": " + processor.describe (index)); setTooltip (processor.kept (index) ? processor.describe (index) + ". Click to bring it back and hear it. Right-click to replace or clear it" : "Empty. Click to keep the present sound here"); repaint(); }
void Card::choose (int what) { if (what == 1) processor.keep (index); else if (what == 2) processor.clear (index); else if (what == 3) { processor.recall (index); processor.playAgain(); } }
void Card::mouseDown (const MouseEvent& e)
{
    if (! e.mods.isPopupMenu()) return; PopupMenu m; const bool full = processor.kept (index); m.addItem (3, "Use and play", full); m.addItem (1, full ? "Replace with the present sound" : "Keep the present sound here"); m.addItem (2, "Clear", full);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (this), [safe = SafePointer<Card> (this)] (int r) { if (safe != nullptr) safe->choose (r); });
}
void Card::mouseUp (const MouseEvent& e) { if (! e.mods.isPopupMenu() && getLocalBounds().contains (e.getPosition())) choose (processor.kept (index) ? 3 : 1); }
void Card::paint (Graphics& g)
{
    // Laid down by hand: never quite straight.
    const float turned[] = { -0.7f, 0.8f, -0.3f, 0.6f, -0.9f, 0.3f, 0.9f, -0.5f }; const auto r = getLocalBounds().toFloat().reduced (3, 2.5f); g.addTransform (AffineTransform::rotation (degreesToRadians (turned[index]), r.getCentreX(), r.getCentreY()));
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillRoundedRectangle (r.translated (0.6f * (float) k, 0.8f * (float) k), 1.5f); }
    const bool full = processor.kept (index); g.setColour (isMouseOver() ? Colour (0xfffbf2d8) : Colour (0xffe6dcc2)); g.fillRect (r); g.setColour (Colour (0x507896aa)); for (int k = 0; k < 3; ++k) g.fillRect (r.getX(), r.getY() + 26 + 13 * (float) k, r.getWidth(), 0.7f);
    g.setFont (art::face (12, true)); g.setColour (full ? art::red : art::ink.withAlpha (0.5f)); g.drawText (String (index + 1), r.reduced (5, 3).removeFromTop (15), Justification::left); if (! full) return;
    g.setFont (art::face (11)); g.setColour (art::pencil); g.drawText (processor.storedNote (index) < 0 ? String() : LampProcessor::noteName (processor.storedNote (index)), r.reduced (5, 3).removeFromTop (15), Justification::right);
    // What was struck, and where.
    const int kind = processor.storedKind (index); const auto shape = lamp::thing (kind).shape; const Colour of[] { Colour (0xff2f6b48), Colour (0xfffbf8ee), Colour (0xff8d2f42), Colour (0xffc3d3ca), Colour (0xffb58a35), Colour (0xff77706a), Colour (0xff9aa0a4), Colour (0xffb9bcbd), Colour (0xff8a5a2a), Colour (0xffd9b35a) }; const Point<float> c (r.getCentreX(), r.getY() + 35); const float turn = (processor.storedPlace (index) + 1 / 12.0f) * MathConstants<float>::twoPi, e = processor.storedEdge (index);
    const auto body = shape == lamp::Shape::tube ? Rectangle<float> (52, 7).withCentre (c) : shape == lamp::Shape::sheet ? Rectangle<float> (42, 25).withCentre (c) : Rectangle<float> (31, 31).withCentre (c); Path p; if (lamp::circular (shape)) { p.addEllipse (body); p.addEllipse (body.withSizeKeepingCentre (9, 9)); } else p.addRectangle (body);
    g.setColour (of[kind]); g.fillPath (p); g.setColour (art::pencil); g.strokePath (p, PathStrokeType (1)); const auto spot = lamp::circular (shape) ? c + Point<float> (std::cos (turn), std::sin (turn)) * 15.5f * e : body.getRelativePoint (processor.storedPlace (index), e); g.setColour (art::red); g.fillEllipse (Rectangle<float> (5.5f, 5.5f).withCentre (spot));
    g.setFont (art::face (8.5f, false, true)); g.setColour (art::pencil); const auto words = StringArray::fromTokens (processor.describe (index), ",", ""); g.drawFittedText (words.size() > 1 ? words[1].trim() + (words.size() > 2 ? " +" + String (words.size() - 2) : String()) : words[0], r.reduced (4, 2).removeFromBottom (13).toNearestInt(), Justification::centred, 1, 0.8f);
}

void Handle::paint (Graphics& g)
{
    // A luggage label.
    g.addTransform (AffineTransform::rotation (-0.008f, (float) getWidth() / 2, (float) getHeight() / 2)); const auto r = getLocalBounds().toFloat().reduced (2, 2.5f); Path p; p.startNewSubPath (r.getX() + 11, r.getY()); p.lineTo (r.getTopRight()); p.lineTo (r.getBottomRight()); p.lineTo (r.getX() + 11, r.getBottom()); p.lineTo (r.getX(), r.getBottom() - 8); p.lineTo (r.getX(), r.getY() + 8); p.closeSubPath();
    for (int k = 3; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.16f)); g.fillPath (p, AffineTransform::translation (0.6f * (float) k, 0.7f * (float) k)); } g.setColour (Colour (isMouseOver() ? 0xffdcb87c : 0xffceaa70)); g.fillPath (p);
    const Point<float> eye (r.getX() + 13, r.getCentreY()); g.setColour (art::red); g.fillEllipse (Rectangle<float> (10, 10).withCentre (eye)); g.setColour (Colour (0xff1e140e)); g.fillEllipse (Rectangle<float> (4, 4).withCentre (eye)); g.setColour (art::ink); g.setFont (art::face (12.5f)); g.drawText ("Drag as WAV", r, Justification::centred);
}
void Handle::mouseDrag (const MouseEvent& e)
{
    if (dragging || e.getDistanceFromDragStart() < 6 || make == nullptr) return;
    dragging = true; if (const auto f = make(); f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}
void Tag::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat().reduced (1); g.setColour (paper ? Colour (over ? 0xffd9c9a0 : 0xffe6dcc2) : Colours::black.withAlpha (over ? 0.2f : 0.45f)); g.fillRoundedRectangle (r, 4); g.setColour (paper ? art::red : art::gilt.withAlpha (over ? 1.0f : 0.75f)); g.drawRoundedRectangle (r, 4, hasKeyboardFocus (true) ? 2.0f : 1.0f);
    g.setFont (art::face (12)); const auto t = r.translated (0, down ? 1.0f : 0.0f); if (paper) { g.setColour (art::ink); g.drawText (getButtonText(), t, Justification::centred); } else art::gold (g, getButtonText(), t, Justification::centred);
}

struct Source { const char* title; const char* gave; const char* page; };
static const Source sources[] = {
    { "WikiDelia: Green Lampshade", "Her own account, quoted by Brian Hodgson in The Guardian, and the search for the shade", "https://wikidelia.net/wiki/Green_Lampshade" },
    { "WikiDelia: Blue Veils and Golden Sands", "How the piece was made, and for whom", "https://wikidelia.net/wiki/Blue_Veils_and_Golden_Sands" },
    { "Teresa Winter: Delia Derbyshire, Sound and Music for the Radiophonic Workshop", "A thesis, University of York, 2015", "https://etheses.whiterose.ac.uk/11590/" } };
About::About() { setTitle ("About Lampshade Oscillator"); setDescription ("In tribute to Delia Derbyshire, who struck a green lampshade and rebuilt its sound on twelve oscillators."); setWantsKeyboardFocus (true); setFocusContainerType (FocusContainerType::keyboardFocusContainer); for (auto& x : sources) addAndMakeVisible (links.add (new Link (x.title, x.page))); addAndMakeVisible (done); done.onClick = [this] { close(); }; }
void About::show() { setVisible (true); toFront (false); if (isShowing()) done.grabKeyboardFocus(); }
bool About::keyPressed (const KeyPress& k) { if (k == KeyPress::escapeKey) close(); return true; }
void About::resized() { const auto r = card(); for (int i = 0; i < links.size(); ++i) links[i]->setBounds (roundToInt (r.getX() + 54), roundToInt (source (i)), 552, 20); done.setBounds (r.toNearestInt().removeFromBottom (72).withSizeKeepingCentre (96, 28)); }
void About::paint (Graphics& g)
{
    g.fillAll (Colours::black.withAlpha (0.62f)); auto r = card(); for (int k = 6; k > 0; --k) { g.setColour (Colours::black.withAlpha (0.1f)); g.fillRoundedRectangle (r.translated (0, 1.5f * (float) k).expanded ((float) k), 5); }
    g.setColour (Colour (0xfff6ecd2)); g.fillRoundedRectangle (r, 3); g.setColour (art::red); g.drawRect (r.reduced (10), 1.5f); g.drawRect (r.reduced (14), 0.6f);
    const auto line = [&] (const String& t, float y, float high, Font f, Colour c, Justification j = Justification::topLeft) { g.setFont (f); g.setColour (c); g.drawFittedText (t, Rectangle<float> (r.getX() + 56, y, r.getWidth() - 112, high).toNearestInt(), j, 5, 1.0f); };
    line ("Lampshade Oscillator", r.getY() + 34, 34, art::face (24, true), art::ink); line ("Version " JucePlugin_VersionString, r.getY() + 68, 18, art::face (11), art::pencil);
    line ("In tribute to Delia Derbyshire, who struck a tatty green lampshade at the BBC Radiophonic Workshop, faded it up into the ringing, took its twelve strongest partials, and rebuilt the sound on twelve oscillators.", r.getY() + 98, 66, art::face (14, false, true), art::ink);
    line ("It was for Blue Veils and Golden Sands: a caravan of camels, crossing a desert.", r.getY() + 184, 20, art::face (12), art::ink); line ("Where this was learned", r.getY() + 232, 20, art::face (13, true), art::red);
    for (int i = 0; i < links.size(); ++i) line (String (sources[i].gave) + ".", source (i) + 20, 18, art::face (11), art::pencil);
    line (String::fromUTF8 ("Copyright \xc2\xa9 2026 Stephen Hobley.\nFree software, with no warranty, under the GNU Affero General Public License, version 3.\nAn independent tribute, not made or endorsed by the BBC."), r.getBottom() - 101, 44, art::face (10.5f), art::pencil, Justification::centred);
}

// The window.
File LampEditor::inDocuments() const { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("Lampshade Oscillator").getNonexistentChildFile ("Strike " + Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S"), ".wav"); }
File LampEditor::manualFor (const File& program)
{
    const String name ("Lampshade Oscillator Manual.pdf"); for (auto& f : { program.getSiblingFile (name), program.getParentDirectory().getSiblingFile ("Resources").getChildFile (name) }) if (f.existsAsFile()) return f;
    return {};
}
void LampEditor::openManual()
{
    const auto f = manualFor (File::getSpecialLocation (File::currentExecutableFile));
    if (f == File() || ! f.startAsProcess()) AlertWindow::showMessageBoxAsync (MessageBoxIconType::InfoIcon, "Lampshade Oscillator", "The manual could not be opened. It is \"Lampshade Oscillator Manual.pdf\", which came with the plugin.");
}
void LampEditor::save()
{
    chooser = std::make_unique<FileChooser> ("Save this strike", inDocuments(), "*.wav");
    chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { const auto f = c.getResult(); if (f != File() && ! processor.writeWav (f.withFileExtension ("wav"))) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Lampshade Oscillator", "That file could not be written."); });
}
void LampEditor::common (Component& c, SettableTooltipClient& t, const char* id, const char* tip) { c.setTitle (processor.state.getParameter (id)->getName (64)); t.setTooltip (tip); content.addAndMakeVisible (c); }
void LampEditor::knob (int x, int y, const char* id, const char* text, const char* tip)
{
    Control c; auto* p = processor.state.getParameter (id); auto s = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow); s->setTextBoxStyle (Slider::TextBoxBelow, false, 66, 15); s->setColour (Slider::textBoxTextColourId, Colour (0xff15171a)); s->setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack); s->setBounds (x - 33, y + 34, 66, 73); common (*s, *s, id, tip); c.slider = std::make_unique<State::SliderAttachment> (processor.state, id, *s);
    const auto unit = p->getLabel(); if (unit == "c/s" || unit == "ms" || unit == "dB" || unit == "s") s->setTextValueSuffix (" " + unit); s->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); c.label = text; c.part = std::move (s); controls.push_back (std::move (c));
}
void LampEditor::lever (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ToggleButton> (text); b->setBounds (x - 9, y - 6, w + 9, 46); common (*b, *b, id, tip); c.button = std::make_unique<State::ButtonAttachment> (processor.state, id, *b); c.part = std::move (b); controls.push_back (std::move (c)); }
void LampEditor::choice (int x, int y, int w, const char* id, const char* text, const char* tip) { Control c; auto b = std::make_unique<ComboBox>(); b->addItemList (dynamic_cast<AudioParameterChoice*> (processor.state.getParameter (id))->choices, 1); b->setBounds (x, y, w, 24); common (*b, *b, id, tip); c.box = std::make_unique<State::ComboBoxAttachment> (processor.state, id, *b); c.label = text; c.part = std::move (b); controls.push_back (std::move (c)); }

void LampEditor::fader (int i)
{
    const auto name = LampProcessor::levelId (i); Control c; auto* p = processor.state.getParameter (name); auto s = std::make_unique<Slider> (Slider::LinearVertical, Slider::NoTextBox); s->setBounds (roundToInt (slot (i)) - 21, 75, 43, 106); common (*s, *s, name.toRawUTF8(), "The level of this oscillator. In the middle it is as strong as it was in the strike. Double-click to put it back there"); c.slider = std::make_unique<State::SliderAttachment> (processor.state, name, *s);
    s->setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue())); s->setPopupDisplayEnabled (true, true, this); c.part = std::move (s); controls.push_back (std::move (c));
}

LampEditor::LampEditor (LampProcessor& p) : AudioProcessorEditor (p), bench (p), processor (p)
{
    setLookAndFeel (&style); addAndMakeVisible (content); content.setInterceptsMouseClicks (false, true); content.addAndMakeVisible (bench); bench.setBounds (0, (int) Bench::top, 540, 274);
    for (int i = 0; i < LampProcessor::stores; ++i) { auto* c = cards.add (new Card (p, i)); content.addAndMakeVisible (c); c->setBounds (18 + 85 * i, 326, 82, 72); }
    content.addAndMakeVisible (again); again.setBounds (706, 330, 116, 28); again.setTooltip ("Strikes it as it was struck last, with the settings as they are now"); again.onClick = [this] { processor.playAgain(); };
    content.addAndMakeVisible (keeper); keeper.setBounds (706, 366, 116, 28); keeper.setTooltip ("Puts everything you have set on the first empty card. It is saved with the song"); keeper.onClick = [this] { for (int i = 0; i < LampProcessor::stores; ++i) if (! processor.kept (i)) { processor.keep (i); break; } };
    content.addAndMakeVisible (handle); handle.setBounds (834, 327, 244, 34); handle.setMouseCursor (MouseCursor::DraggingHandCursor); handle.setRepaintsOnMouseActivity (true); handle.setTooltip ("Drag from here to a track, a folder or the Studio's window. The file is kept in Documents, Lampshade Oscillator"); handle.make = [this] { const auto f = inDocuments(); return processor.writeWav (f) ? f : File(); };
    content.addAndMakeVisible (saver); saver.setBounds (836, 366, 240, 28); saver.onClick = [this] { save(); };
    presets.getProperties().set ("framed", true); presets.addItemList (LampProcessor::presetNames(), 1); presets.setTextWhenNothingSelected ("Choose a sound"); presets.setTitle ("Presets"); content.addAndMakeVisible (presets); presets.setBounds (252, 9, 230, 24); presets.onChange = [this] { processor.usePreset (presets.getSelectedItemIndex()); };

    struct K { const char *id, *name, *help; }; int x = 600, y = 187;
    groups.push_back ({ "", { 540, 52, 546, 258 } }); for (int i = 0; i < 12; ++i) fader (i);
    for (const K& k : { K { "rebuilt", "Oscillators", "How loud the twelve oscillators are. At 0 they are off" }, { "oscrise", "Rise", "How slowly they are faded up" }, { "oscfall", "Fall", "How slowly they fade when the key is let go. After a click of the mouse they hold for four seconds" }, { "drift", "Drift", "How far the levels wander by themselves, as if twelve hands were on them" }, { "driftspeed", "Speed", "How quickly they wander" } }) { knob (x, y, k.id, k.name, k.help); x += 71; }
    choice (968, y + 54, 104, "wave", "Wave", "Pure tones, or with odd harmonics added");
    y = 404; groups.push_back ({ "The strike", { 14, y, 732, 122 } }); choice (28, y + 38, 122, "thing", "", "What is struck. The shades, the gong and the cymbal were measured; the others are calculated from their shapes"); choice (28, y + 86, 122, "beater", "Beater", "What it is struck with, from soft to hard"); x = 196;
    for (const K& k : { K { "round", "Round", "Where it is struck: round the rim, or along the tube or sheet. Clicking on it sets this too" }, { "edge", "Edge", "How near the edge: 0 is the middle. On the tube and the sheet, how far across" }, { "pitch", "Pitch", "Higher or lower, in semitones" }, { "ring", "Ring", "How long it rings" }, { "shimmer", "Shimmer", "How far out of round it is, which sets how fast its pairs of tones beat. At 0 they do not" }, { "knock", "Knock", "The clatter at the very start" }, { "vary", "Vary", "How much one strike differs from the next" }, { "struck", "Level", "How loud the strike is, against the oscillators" } }) { knob (x, y, k.id, k.name, k.help); x += 71; }
    groups.push_back ({ "The keys", { 754, y, 332, 122 } }); choice (768, y + 46, 128, "way", "Notes", "Copied on tape: one strike, at another speed for each key. Struck afresh: a bigger or smaller one for each key"); lever (768, y + 76, 140, "release", "Cut at release", "Letting go of a key cuts the ringing. Off, it rings until it dies"); knob (1040, y, "output", "Output", "Loudness");
    y = 534; groups.push_back ({ "Razor blade", { 14, y, 416, 122 } }); lever (28, y + 30, 140, "without", "Without the strike", "Takes off the start, and fades up into the ringing"); lever (28, y + 74, 110, "over", "Turn over", "Backwards. Chop sets how long it is"); knob (208, y, "cut", "Cut", "How much is taken off the start"); knob (279, y, "rise", "Rise", "How slowly the rest is faded up"); lever (322, y + 30, 90, "chop", "Chop", "Cuts each note to a length, in time with the song"); choice (322, y + 86, 96, "choplength", "", "The length of each piece of tape");
    groups.push_back ({ "Ring modulator", { 438, y, 368, 122 } }); lever (452, y + 30, 70, "ringmod", "On", "Multiplies the sound by another tone"); choice (452, y + 86, 116, "ringway", "Its pitch", "In step with each key, or always the same"); x = 624; for (const K& k : { K { "ringratio", "Ratio", "When it follows the key: its pitch against the note's" }, { "ringhz", "Fixed at", "When it is fixed: its pitch" }, { "ringmuch", "Amount", "How much is changed" } }) { knob (x, y, k.id, k.name, k.help); x += 70; }
    groups.push_back ({ "Filter", { 814, y, 272, 122 } }); lever (828, y + 50, 62, "filter", "On", "Takes away part of the sound"); knob (960, y, "lowcut", "Low cut", "Takes away what is below"); knob (1040, y, "highcut", "High cut", "Takes away what is above");
    y = 664; groups.push_back ({ "Tape", { 14, y, 286, 118 } }); lever (28, y + 50, 62, "tape", "On", "Recorded on tape"); knob (174, y, "drive", "Drive", "How far it is recorded too loud"); knob (254, y, "wobble", "Wobble", "An unsteady machine");
    groups.push_back ({ "Echo", { 308, y, 498, 118 } }); lever (322, y + 50, 62, "echo", "On", "Repeats off tape"); choice (400, y + 55, 122, "echosync", "Step", "In time with the song, or free"); x = 590; for (const K& k : { K { "echotime", "Time", "When it is free: the time between repeats" }, { "again", "Repeats", "How much goes round again" }, { "echomuch", "Amount", "How loud the repeats are" } }) { knob (x, y, k.id, k.name, k.help); x += 80; }
    groups.push_back ({ "Plate", { 814, y, 272, 118 } }); lever (828, y + 50, 62, "plate", "On", "A big metal plate, for reverberation"); knob (960, y, "platetime", "Length", "How long it lasts"); knob (1040, y, "platemuch", "Amount", "How loud it is");
    content.addAndMakeVisible (help); help.setBounds (822, 9, 48, 25); help.setTooltip ("Opens the manual, a PDF"); help.onClick = [this] { openManual(); };
    content.addAndMakeVisible (about); about.setBounds (876, 9, 52, 25); about.setTooltip ("What this is"); about.onClick = [this] { card.show(); }; content.addChildComponent (card); card.setBounds (0, 0, width, height);
    setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) width / height); setResizeLimits (width * 2 / 3, height * 2 / 3, width * 2, height * 2); setSize (width, height); timerCallback(); startTimerHz (40);
}
void LampEditor::timerCallback()
{
    bench.look(); if (const int n = processor.changes; n != seen) { seen = n; bool room = false; for (auto* c : cards) c->refresh(); for (int i = 0; i < LampProcessor::stores; ++i) room |= ! processor.kept (i); keeper.setEnabled (room); }
    const float db = Decibels::gainToDecibels (processor.level.load(), -50.0f); const int now = roundToInt (116 * jlimit (0.0f, 1.0f, (db + 50) / 50)); const auto say = bench.drawn() ? String (bench.percent()) + "% hard" : LampProcessor::noteName (processor.lastNote) + ": click on it to strike it"; if (now != bar || say != said) { bar = now; said = say; repaint (0, 0, getWidth(), getHeight() * 44 / height); }
    // The twelve pitches, and a lamp for each that follows its level.
    const auto s = processor.settings(); const auto t = lamp::twelve (s.strike); const double ratio = lamp::ratioFor (processor.lastNote, s.strike) * s.bend; const bool ringing = processor.level > 0.003f && s.rebuilt > 0; String all; bool lit = false;
    for (size_t i = 0; i < 12; ++i) { const double f = t[i].hertz * ratio; hertz[i] = f < 9999.5 ? (f < 999.95 ? String (f, 1) : String (roundToInt (f))) : String (f / 1000, 1) + "k"; all << hertz[i] << ' '; const float g = ringing ? (float) jlimit (0.0, 1.0, t[i].much * std::pow (s.bank.level[i], 0.6) * processor.wander[i] / 1.4) : 0.0f; if (std::abs (g - glow[i]) > 0.02f || (g <= 0 && glow[i] > 0)) { glow[i] = g; lit = true; } }
    const auto area = [&] (float y, float h) { const float k = (float) getWidth() / width; repaint (Rectangle<float> (548 * k, y * k, 532 * k, h * k).toNearestInt()); }; if (lit) area (58, 24); if (all != pitches) { pitches = all; area (178, 18); }
}
void LampEditor::paint (Graphics& g)
{
    g.addTransform (AffineTransform::scale ((float) getWidth() / width)); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); backdrop.draw (g, 0);
    g.setFont (art::face (18.5f, true)); art::gold (g, "Lampshade Oscillator", { 30, 6, 216, 30 }, Justification::centredLeft); g.setFont (art::face (12, false, true)); art::gold (g, said, { 502, 7, 312, 28 }, Justification::centredLeft); g.setColour (bar > 108 ? Colour (0xffe04a30) : Colour (0xffe2a03c)); g.fillRoundedRectangle (942.0f, 19.0f, (float) bar, 5.0f, 2);
    for (int i = 0; i < 12; ++i) { const Point<float> c (slot (i), 69.5f); const float v = glow[(size_t) i]; g.setColour (Colour (0xff3a1c10).interpolatedWith (Colour (0xffffc860), v)); g.fillEllipse (Rectangle<float> (6.4f, 6.4f).withCentre (c)); if (v > 0.05f) { g.setGradientFill (ColourGradient (Colour (0xffffb040).withAlpha (0.55f * v), c, Colours::transparentBlack, c.translated (11, 0), true)); g.fillEllipse (Rectangle<float> (22, 22).withCentre (c)); } g.setFont (art::face (10)); art::engraved (g, hertz[(size_t) i], { c.x - 21, 179, 42, 15 }, Justification::centred); }
    g.setFont (art::face (12.5f, true)); for (auto& x : groups) art::engraved (g, x.title, x.area.toFloat().withTrimmedLeft (22).withTrimmedTop (4).withHeight (18), Justification::centredLeft);
    g.setFont (art::face (11)); for (auto& c : controls) if (c.label.isNotEmpty()) { const auto r = c.part->getBounds().toFloat(); art::engraved (g, c.label, { r.getX() - (c.slider ? 6.0f : -2.0f), r.getY() - (c.slider ? 14.0f : 17.0f), r.getWidth() + 12, 15 }, c.slider ? Justification::centred : Justification::centredLeft); }
}
void LampEditor::resized() { content.setBounds (0, 0, width, height); content.setTransform (AffineTransform::scale ((float) getWidth() / width)); }
