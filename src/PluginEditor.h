/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
/* A guitar against a wall at night, the street lamp behind a blind, two valves for eyes. Its knobs and its pickup switch are the plugin's; strings that
 * sound swing, the frets under the fingers glow, the smoke drifts, the eyes look up. Below: a strip of film (the patterns), twelve keys that glow like
 * embers, an amp covered in leather with the knobs, a heating coil around each. All of it is a rendered 3D model in two pictures, at rest and with every
 * light on (tools/design); this code cuts the lights out of the second one. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace ml_ui {
class Panel;
class Control : public juce::Component      /* a knob in its heating coil; on the guitar: the printed figures turn */
{
public:
    Control(Panel &, int param, float size, int at);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; const float k; const int at; float drawn = -1;      /* k: its size, 1 below, less on the guitar, 2: the fader; at: which one */
private:
    void ember(juce::Graphics &, float v); void slider(juce::Graphics &, float v); Panel &panel; float start = 0; bool open = false; juce::Image glow; float glowFor = -1; const void *glowOf = nullptr;
};
class Pad : public juce::Component        /* a key or a picture of the film, lit from within */
{
public:
    enum Kind { PLAY, COIL, HAND, SLOT, LOW };      /* a way of playing; the neck's or the bridge's pickup; the pattern hand; a pattern; a low key that is played (F0 to B0) */
    Pad(Panel &, Kind, int which);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    bool hitTest(int x, int y) override;      /* the button, not its glow */
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); } void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const; void tick(float dt); juce::String name() const; int param() const;
    const Kind kind; const int which; static const char *lowName(int i);
private:
    void choose(); Panel &panel; float glow = -1, shown = -1; bool held = false; juce::String seen;
};
class Lamp : public juce::Component       /* DOUBLE, SOLO, MPE, SPREAD, LOW KEYS, HOLD, and the tremolo's SYNC and MONO: a small lamp, its name beside it */
{
public:
    Lamp(Panel &, int param);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    bool hitTest(int, int y) override { return y < (param == mlp::SYNC || param == mlp::MONO ? 18 : 28); }      /* (below it a knob begins) */
    void tick(float dt);
    const int param; static int piece(int param);
private:
    Panel &panel; float glow = -1, shown = -1;
};
class Words : public juce::Component      /* a small window: click for the list */
{
public:
    Words(Panel &, int param); void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override; void tick(); const int param;
private:
    Panel &panel; float seen = -1;
};
class Steps : public juce::Component      /* the pattern's thirty-two sixteenths */
{
public:
    explicit Steps(Panel &); void paint(juce::Graphics &) override; void tick();
private:
    Panel &panel; int step = -2, pat = -1;
};
class Stage : public juce::Component      /* the guitar */
{
public:
    explicit Stage(Panel &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override; void mouseMove(const juce::MouseEvent &) override; void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void step(float dt); void fit(int w, int h, const pics::Rgb &dark, const pics::Rgb &lit, const pics::Rgb &open);
    static constexpr int W = 1500, H = 582; void pickup(int to);
    static juce::Point<float> at(float x, float y, float z = 0);      /* the guitar's own drawing (tools/design/scene.py) as the camera sees it */
    static juce::Point<float> onString(int s, float fret); static juce::Point<float> bridge(int s);
    static juce::Rectangle<int> selector() { return { 302, 442, 92, 84 }; }
private:
    Panel &panel; juce::Image wall, front, sign, sel[5], fume; std::vector<uint8_t> drift, back_; std::vector<float> lamp; std::vector<uint8_t> tone; float dense[256] {}, when = 0, wind = 0, waits = 0; void blow(); float neon = 0, neonShown = -1, due = 0, swing[6] {}, swingShown[6] {}, fret[6] { -1, -1, -1, -1, -1, -1 }, fretShown[6] {}; int selShown = -1; juce::Random dice { 3 }; float phase = 0; bool first = true;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Coffee : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 960, BOARD = 582;
    explicit Panel(GuitarProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir); void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0);
    static std::vector<szoom::Section> sections();
    juce::String text(int p) const; void show(int p); void say(const juce::String &t, double ms = 1300);
    void set(int p, float v); void turn(juce::Component *who, int p, int steps); void list(juce::Component &, int p);
    void tick(float dt);
    juce::Font font(float h, float kern = .06f) const { return juce::Font(juce::FontOptions(face)).withHeight(h).withExtraKerningFactor(kern); }
    GuitarProcessor &proc; juce::Typeface::Ptr face;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Pad> pads; juce::OwnedArray<Lamp> lamps; juce::OwnedArray<Words> words; Stage stage; Steps steps;
    Coffee kofi; Help help { "molloch" };
    enum { BLOCK = 0, FRAME = 12, STEP = 17, LAMP = 49, DIAL = 57, RAIL = 73, PIECES = 74 };
    struct Look { juce::Image dark, piece[PIECES], coil[RAIL - DIAL], rail; std::vector<float> turn, far; double px = 0; int made = 0; };      /* coil: the lit ring as pixels; turn, far: where each of them lies on it */
    static juce::Rectangle<int> place(int piece);      /* what is cut out of the lit picture */
    void shine(juce::Graphics &, const juce::Component &, int piece, float opacity) const;
    juce::Image cap[2];      /* of the fader: at rest, with the embers under it */
    const Look &look() const { return zoomed && closer.px > 0 ? closer : plain; }
private:
    void make(Look &, double s, bool guitar); Look plain, closer; bool zoomed = false;
    void timerCallback() override; void menu(); void done(bool keep);
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class GuitarEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GuitarEditor(GuitarProcessor &);
    ~GuitarEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060708)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    ml_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    double wanted() const;
    GuitarProcessor &proc; bool ready = false; double nearBefore = 0;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarEditor)
};
