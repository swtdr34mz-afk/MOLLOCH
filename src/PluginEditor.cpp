/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Places.h"
using namespace ml_ui; using namespace mlp; using juce::Colour;

/* the layout is that of tools/design/scene.py */
namespace {
const Colour EMBER(0xffff8438), HOT(0xffffd9a8), INK(0xffff9a58), CREAM(0xffdcd4bc), PRINT(0xff3a3732);      /* one light for everything that glows: the valves' */
constexpr int rowK[16] = { FRET, NOISE, VIB, HUMAN, SWING, RATE, DEPTH, WAVE, DRIVE, BASS, MID, TREBLE, REPEATS, DELAY, DECAY, HALL };
const juce::Rectangle<int> DISPLAY(1235, 676, 222, 44), PREV(1235, 676, 34, 44), NEXT(1423, 676, 34, 44), SAVE(1382, 733, 66, 26), NAME(1269, 676, 154, 44);
struct Group { const char *name; int from, to, row; }; constexpr Group GROUPS[] = { { "HAND", 0, 2, 0 }, { "GROOVE", 3, 4, 0 }, { "TREMOLO", 5, 7, 0 }, { "AMP", 0, 3, 1 }, { "DELAY", 4, 5, 1 }, { "HALL", 6, 7, 1 } };
constexpr float TITLE[2] = { 662, 805 }; constexpr int LAMPX = 1262, LAMPY[5] = { 744, 773, 802, 831, 860 }, HOLDX = 1386; constexpr float FROM = -135, SPAN = 270;
juce::Point<float> pt(places::At a) { return { a.x, a.y }; }
const juce::StringArray OCT { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
juce::String keyName(int n) { return OCT[n % 12] + juce::String(n / 12 - 2); }
void glowText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, juce::Colour c, float a = 1, int how = juce::Justification::centred) { for (int i = 0; i < 8; i++) { const float q = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(EMBER.withAlpha(0.055f * a)); g.drawText(t, r.translated(2.2f * std::cos(q), 2.2f * std::sin(q)), how, false); } g.setColour(c.withMultipliedAlpha(a)); g.drawText(t, r, how, false); }
}

Control::Control(Panel &p, int pr, float size, int i) : param(pr), k(size), at(i), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { if (k > 1) return std::abs(getX() + x - 28) < 16 && std::abs(getY() + y - 872) < 51; if (param == DRIVE && getX() + x < 45) return false; /* there is the fader */ const float c = (float)getWidth() * 0.5f; return juce::Point<float>((float)x, (float)y).getDistanceFrom({ c, c }) < (k < 1 ? 33.0f : 60.0f); }
/* the tone of the drive: the coil, pulled straight, glows from below up to the cap */
void Control::slider(juce::Graphics &g, float v)
{
    const auto o = getPosition().toFloat(); const float way = places::FADLOW - places::FADTOP, y = places::FADLOW - way * v - o.y; const auto r = Panel::place(Panel::RAIL).toFloat() - o; const auto &rail = panel.look().rail;
    if (rail.isValid() && v > .004f) for (int i = 0; i < 6; i++) { juce::Graphics::ScopedSaveState s(g); if (i == 0) g.reduceClipRegion(juce::Rectangle<float>(0, y - 2, (float)getWidth(), (float)getHeight()).toNearestInt()); else g.reduceClipRegion(0, juce::roundToInt(y - 2) - i, getWidth(), 1); g.setOpacity(juce::jmin(1.0f, v * 12) * (i ? 1 - (float)i / 6 : 1.0f)); g.drawImage(rail, r); }
    const juce::Rectangle<float> c(places::FCAPX - o.x, places::FCAPY - o.y + way * (.5f - v), places::FCAPW, places::FCAPH); g.setOpacity(1);
    for (int i = 0; i < 5; i++) { g.setColour(juce::Colours::black.withAlpha(.13f)); g.fillRoundedRectangle(c.reduced(3.4f, 3.4f).translated(2.2f, 2.6f).expanded((float)i * .9f), 2.0f + (float)i * .8f); }
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.setOpacity(1); g.drawImage(panel.cap[0], c); if (const float l = juce::jmin(1.0f, v * 6); l > 0) { g.setOpacity(l); g.drawImage(panel.cap[1], c); }
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float v = drawn = pr->getValue(), c = (float)getWidth() * 0.5f, rad = juce::MathConstants<float>::pi / 180;
    if (k > 1) { slider(g, v); if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(EMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1.5f), 6, 2.0f); } return; }
    if (k < 1) {      /* on the guitar: figures on the skirt, one for each tenth of the way. They turn with the knob and are read below it, where the skirt is free */
        const float span = 290 * rad, r = 25.6f; const auto cap = pt(places::GCAP[at]) - getPosition().toFloat(); g.setFont(panel.font(10.4f, 0));
        for (int n = 0; n <= 9; n++) { const float a = (v - (float)n / 9.0f) * span, seen = juce::jlimit(0.0f, 1.0f, (cap.getDistanceFrom({ c - r * std::sin(a), c + r * std::cos(a) }) - 23.6f) / 3.0f); if (seen <= 0) continue;      /* a figure goes behind the cap as a whole, it is never cut */
            juce::Graphics::ScopedSaveState turn(g); g.addTransform(juce::AffineTransform::rotation(a, c, c)); const bool here = std::abs(a) < 0.17f; g.setColour(PRINT.withAlpha((here ? 1.0f : 0.90f) * seen)); g.drawText(juce::String(n + 1), juce::Rectangle<float>(c - 9, c + r - 5.5f, 18, 11), juce::Justification::centred, false); }
        juce::Path m; const float y = c + 35.2f; m.addTriangle(c - 3.6f, y + 5.4f, c + 3.6f, y + 5.4f, c, y); g.setColour(Colour(0xfff0ead8).withAlpha(.45f)); g.fillPath(m, juce::AffineTransform::translation(.7f, .9f)); g.setColour(Colour(0xff25221d)); g.fillPath(m);      /* the mark they are read at */
    } else {      /* the coil glows as far as the knob is turned, a cream line on the skirt points there */
        if (v > .0015f) ember(g, v);
        const auto p = pt(places::SKIRT[at]) - getPosition().toFloat(); const float a = (FROM + SPAN * v) * rad; auto line = [&](float r0, float r1, float w, Colour q) { juce::Path l; l.startNewSubPath(p.x + r0 * std::sin(a), p.y - r0 * std::cos(a)); l.lineTo(p.x + r1 * std::sin(a), p.y - r1 * std::cos(a)); g.setColour(q); g.strokePath(l, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::butt)); };
        line(31.0f, 37.4f, 3.6f, juce::Colours::black.withAlpha(.45f)); line(31.3f, 37.0f, 2.4f, Colour(0xffe8e2cc));
    }
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { const float r = k < 1 ? 32.0f : 60.0f; g.setColour(EMBER); g.drawEllipse(c - r, c - r, 2 * r, 2 * r, 2.5f); }
}
/* the coil glows sharply up to where the knob points, its light on the leather and on the skirt fades away beyond */
void Control::ember(juce::Graphics &g, float v)
{
    const auto &l = panel.look(); const auto &src = l.coil[at]; if (!src.isValid()) return;
    if (std::abs(v - glowFor) > 1e-5f || glowOf != src.getPixelData().get() || !glow.isValid()) {
        const int w = src.getWidth(), h = src.getHeight(); jassert((size_t)(w * h) == l.turn.size()); if ((size_t)(w * h) != l.turn.size()) return; const float to = SPAN * v; juce::Image im(juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        { const juce::Image::BitmapData a(src, juce::Image::BitmapData::readOnly), b(im, juce::Image::BitmapData::writeOnly); size_t i = 0; const float px = (float)l.px;
            for (int y = 0; y < h; y++) for (int x = 0; x < w; x++, i++) {
                const float t = l.turn[i], r = l.far[i], out = juce::jmax(t - to, -t), across = 57.3f / juce::jmax(8.0f, r) / px; const bool ring = r > 40.5f && r < 53.5f && out < 60; float k;
                { const float z = juce::jlimit(0.0f, 1.0f, (22 - out) / 34); const float f = juce::jlimit(0.0f, 1.0f, (69 - r) / 15); k = z * z * (3 - 2 * z) * juce::jmin(1.0f, .25f + to / 40) * f * f * (3 - 2 * f); } if (ring) k = juce::jmax(t < 0 || to > SPAN - .5f ? k : 0.0f, t < -12 ? 0.0f : juce::jlimit(0.0f, 1.0f, .5f - (t - to) / across)); if (k <= 0) continue;
                const auto q = *(const juce::PixelARGB *)a.getPixelPointer(x, y); const int m = (int)(k * 256); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)(q.getAlpha() * m >> 8), (uint8_t)(q.getRed() * m >> 8), (uint8_t)(q.getGreen() * m >> 8), (uint8_t)(q.getBlue() * m >> 8)); } }
        glow = pics::finished(im); glowFor = v; glowOf = src.getPixelData().get();
    }
    g.setOpacity(1); g.drawImage(glow, (Panel::place(Panel::DIAL + at) - getPosition()).toFloat());
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (k > 1 ? (e.mods.isShiftDown() ? 4 : 1) * (places::FADLOW - places::FADTOP) : e.mods.isShiftDown() ? 1100.0f : 240.0f)), to = p->convertTo0to1(p->convertFrom0to1(v));
    if (std::abs(to - p->getValue()) > 1e-6f) p->setValueNotifyingHost(to);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; swtd::gestureEnd(panel.proc.param(param)); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * (param == FRET ? 1.0f / 12 : param == WAVE ? 1.0f / 3 : param == RATE && panel.proc.value(SYNC) > .5f ? 1.0f / NSWAY : 0.02f)); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

const char *Pad::lowName(int i) { static const char *n[] = { "SLIDE", "RING", "STOP", "DOWN", "UP", "KNOCK", "SCRATCH" }; return n[juce::jlimit(0, 6, i)]; }
Pad::Pad(Panel &p, Kind kd, int w) : kind(kd), which(w), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(kd == PLAY ? shownAs(ART, (float)wayOf(w)) : kd == COIL ? juce::String(w ? "BRIDGE" : "NECK") : kd == LOW ? juce::String(lowName(w)) : kd == HAND ? "PATTERN" : "PATTERN " + juce::String(w + 1)); }
int Pad::param() const { return kind == PLAY ? ART : kind == COIL ? PICKUP : kind == HAND ? PATTERN : kind == SLOT ? S1 + which : kind == LOW && which == 0 ? SLIDE : -1; }
juce::String Pad::name() const { if (kind == PLAY) { static const char *n[] = { "OPEN", "MUTE", "DEAD" }; return n[wayOf(which)]; } if (kind == COIL) return which ? "BRIDGE" : "NECK"; return kind == LOW ? juce::String(lowName(which)) : kind == HAND ? juce::String("PATTERN") : shownAs(S1 + which, panel.proc.value(S1 + which)); }
bool Pad::on() const { auto &b = *panel.proc.band; const int low = panel.proc.lowKeys; if (kind == LOW) return (low >> (ml::K_SLIDE - ml::K_OPEN + which) & 1) || (which == 0 && panel.proc.value(SLIDE) > .5f); const bool hand = panel.proc.value(PATTERN) > .5f || (low & (15 << 12)); return kind == PLAY ? b.lampArt == which : kind == COIL ? b.lampPick == (which ? 4 : 0) : kind == HAND ? hand : hand && b.lampSlot == which; }
bool Pad::hitTest(int x, int y)
{
    const auto c = getLocalBounds().toFloat().getCentre(); const float u = std::abs((float)x + .5f - c.x), v = std::abs((float)y + .5f - c.y); return kind == HAND || kind == SLOT ? u <= 52 && v <= 35 : u <= 58 && v <= 24;
}
void Pad::tick(float dt) { const float to = on() ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 18); if (std::abs(glow - to) < 0.01f) glow = to; const auto n = name(); if (std::abs(glow - shown) > 0.004f || n != seen || (param() >= 0 && panel.proc.midiLearn.isLearning(panel.proc.param(param())->getParameterIndex()))) { seen = n; repaint(); } }
void Pad::paint(juce::Graphics &g)
{
    shown = glow; const float k = juce::jmax(0.0f, glow); const auto c = getLocalBounds().toFloat().getCentre(); panel.shine(g, *this, kind == PLAY ? Panel::BLOCK + which : kind == COIL ? Panel::BLOCK + 2 + which : kind == LOW ? Panel::BLOCK + 5 + which : Panel::FRAME + (kind == HAND ? 0 : 1 + which), k);
    if (kind == HAND || kind == SLOT) {      /* the title over the picture, in its own shadow */
        juce::StringArray l; if (kind == HAND) { l.add("PATTERN"); l.add(panel.proc.value(PATTERN) > .5f ? "ON" : "OFF"); } else { const auto t = name(); if (t.containsChar(' ')) { l.add(t.upToFirstOccurrenceOf(" ", false, false)); l.add(t.fromFirstOccurrenceOf(" ", false, false)); } else l.add(t); }
        { const auto r = juce::Rectangle<float>(104, 70).withCentre(c); juce::ColourGradient d(juce::Colours::black.withAlpha(.44f - .20f * k), c.x, c.y, juce::Colours::black.withAlpha(0.f), c.x + 54, c.y, true); d.addColour(.45, juce::Colours::black.withAlpha(.30f - .14f * k)); g.setGradientFill(d); juce::Graphics::ScopedSaveState s(g); g.addTransform(juce::AffineTransform::scale(1, .58f, c.x, c.y)); g.fillEllipse(r.withSizeKeepingCentre(108, 108)); }
        for (int i = 0; i < l.size(); i++) { auto f = panel.font(15, .07f); if (const float w = juce::GlyphArrangement::getStringWidth(f, l[i]); w > 92) f = f.withHorizontalScale(juce::jmax(.76f, 92 / w)); g.setFont(f); const auto r = juce::Rectangle<float>(104, 18).withCentre({ c.x, c.y + 16 * ((float)i - (float)(l.size() - 1) * .5f) }); g.setColour(juce::Colours::black.withAlpha(.20f)); for (int z = 0; z < 8; z++) { const float b = (float)z * .7854f; g.drawText(l[i], r.translated(2.0f * std::cos(b), .5f + 2.0f * std::sin(b)), juce::Justification::centred, false); } g.setColour(juce::Colours::black.withAlpha(.75f)); g.drawText(l[i], r.translated(.8f, 1.0f), juce::Justification::centred, false); g.setColour(CREAM.interpolatedWith(Colour(0xffffeed4), k)); g.drawText(l[i], r, juce::Justification::centred, false); }
        if (kind == SLOT && isMouseOver()) { juce::Path a; const float y = c.y + 27; a.addTriangle(c.x - 5.5f, y - 3, c.x + 5.5f, y - 3, c.x, y + 3.5f); g.setColour(juce::Colours::black.withAlpha(.6f)); g.fillPath(a, juce::AffineTransform::translation(.8f, 1)); g.setColour(Colour(0xffffeed4)); g.fillPath(a); }
    }
    if (param() >= 0 && panel.proc.midiLearn.isLearning(panel.proc.param(param())->getParameterIndex())) { g.setColour(EMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(6), 8, 2.5f); }
}
void Pad::choose()
{
    if (kind == COIL) panel.stage.pickup(which ? 4 : 0);
    else if (kind == PLAY) { panel.proc.ask(which); panel.set(ART, (float)wayOf(which)); panel.say(shownAs(ART, (float)wayOf(which))); }
    else if (kind == HAND) { const bool to = panel.proc.value(PATTERN) < .5f; panel.set(PATTERN, to ? 1.0f : 0.0f); panel.say(to ? "HOLD A CHORD" : "PATTERN   OFF"); repaint(); }
    else { panel.proc.askSlot(which); panel.set(SLOT, (float)which); if (panel.proc.value(PATTERN) < .5f) panel.set(PATTERN, 1); panel.say(name()); }
}
void Pad::mouseDown(const juce::MouseEvent &e)
{
    if (kind == LOW && which == 0 && !e.mods.isPopupMenu()) { const bool to = panel.proc.value(SLIDE) < .5f; panel.set(SLIDE, to ? 1.0f : 0.0f); panel.say(to ? "SLIDE   ON" : "SLIDE   OFF"); return; }
    if (kind == LOW && which > 0) { if (!e.mods.isPopupMenu()) { held = true; panel.proc.fromPanel(juce::MidiMessage::noteOn(1, ml::K_SLIDE + which, .85f)); } return; }
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param())); return; }
    if (kind == SLOT && e.y > getHeight() / 2 + 17) panel.list(*this, S1 + which); else choose();
}
void Pad::mouseUp(const juce::MouseEvent &) { if (held) panel.proc.fromPanel(juce::MidiMessage::noteOff(1, ml::K_SLIDE + which)); held = false; }
void Pad::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { if (kind == SLOT) panel.turn(this, S1 + which, -swtd::wheelSteps(this, w)); }

Lamp::Lamp(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
int Lamp::piece(int p) { return p == TWICE ? 0 : p == SOLO ? 1 : p == MPE ? 2 : p == SPREAD ? 3 : p == LOWKEYS ? 4 : p == SYNC ? 5 : p == MONO ? 6 : 7; }
void Lamp::tick(float dt) { const float to = panel.proc.value(param) > .5f ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 14); if (std::abs(glow - to) < 0.01f) glow = to; if (std::abs(glow - shown) > 0.004f || panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) repaint(); }
void Lamp::paint(juce::Graphics &g)
{
    shown = glow; const float k = juce::jmax(0.0f, glow); panel.shine(g, *this, Panel::LAMP + piece(param), k);
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(EMBER); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1), 6, 2); }
}
void Lamp::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; }
    panel.set(param, panel.proc.value(param) > .5f ? 0.0f : 1.0f); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param)));
}

Words::Words(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Words::tick() { const float v = panel.proc.value(param); if (v != seen) { seen = v; repaint(); } }
void Words::paint(juce::Graphics &g)
{
    if (param == ECHO) { g.setFont(panel.font(13, .08f)); glowText(g, shownAs(param, panel.proc.value(param)), getLocalBounds().toFloat().withTrimmedRight(4), INK, 1, juce::Justification::centredRight); return; }
    g.setFont(panel.font(14.2f, .06f)); glowText(g, shownAs(param, panel.proc.value(param)), getLocalBounds().toFloat().withTrimmedRight(16), INK); juce::Path a; const float x = (float)getWidth() - 13, y = (float)getHeight() * .5f; a.addTriangle(x - 4.5f, y - 2.6f, x + 4.5f, y - 2.6f, x, y + 3.4f); g.setColour(EMBER.withAlpha(.9f)); g.fillPath(a);
}
void Words::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } panel.list(*this, param); }
void Words::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w) { panel.turn(this, param, -swtd::wheelSteps(this, w)); }

Steps::Steps(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
void Steps::tick() { auto &b = *panel.proc.band; const int s = b.lampStep, t = panel.proc.choice(S1 + juce::jlimit(0, 3, b.lampSlot.load())); if (s != step || t != pat) { step = s; pat = t; repaint(); } }
void Steps::paint(juce::Graphics &g)
{
    const auto &p = ml::PATTERNS[ml::patternFor(pat)];
    for (int i = 0; i < ml::STEPS; i++) { const char c = p.play[i], f = p.force[i]; const bool rest = c == '.' || c == '|'; panel.shine(g, *this, Panel::STEP + i, i == step ? 1.0f : rest ? 0.0f : f >= '8' ? .52f : .28f); }
}

/* ---- the guitar */
Stage::Stage(Panel &p) : panel(p) { setOpaque(true); }
juce::Point<float> Stage::at(float x, float y, float z)
{
    static const float tilt = 13 * juce::MathConstants<float>::pi / 180, ct = std::cos(tilt), st = std::sin(tilt); static constexpr float D = 34;
    static const float oy = [] { const float b = (480 - 292.8f) / (100 * D), dy = st + b * ct, dz = -ct + b * st, t = -ct * D / dz; return -st * D + dy * t; }();      /* the point (.., 496) of the drawing lies at 292.8 */
    const float X = -8.3f + .008f * x, Y = oy + .8f * 4.96f - .008f * y, Z = .8f * z, v = Y + st * D, w = Z - ct * D, dep = v * st - w * ct; return { 750 + 100 * D * X / dep, 480 - 100 * D * (v * ct + w * st) / dep };
}
juce::Point<float> Stage::bridge(int s) { static const float y[6] = { 400, 428, 456, 485, 513, 541 }; return at(406 - (y[s] - 400) * .04f, y[s], .385f); }
juce::Point<float> Stage::onString(int s, float f)
{
    static const float y[6] = { 400, 428, 456, 485, 513, 541 }; const float x = 392 + 1797 * std::pow(2.0f, -juce::jmax(0.0f, f) / 12.0f), end = 472 + 24.4f * (float)s; return at(x, y[s] + (end - y[s]) / 916.0f * (x - 384), juce::jmap(x, 406.0f, 2140.0f, .385f, .525f));
}
/* how: a piece of the lit picture with soft edges; what stands in front of the bare wall (behind it the smoke drifts); the light that comes to a picture, to be added */
enum Cut { PIECE, FRONT, MORE };
static juce::Image cutOut(Cut how, const pics::Rgb &a, const pics::Rgb *other, juce::Rectangle<int> r, float feather)
{
    juce::Image im(juce::Image::ARGB, juce::jmax(1, r.getWidth()), juce::jmax(1, r.getHeight()), true, juce::SoftwareImageType()); const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < r.getHeight(); y++) for (int x = 0; x < r.getWidth(); x++) {
        const int sx = r.getX() + x, sy = r.getY() + y; if (sx < 0 || sy < 0 || sx >= a.w || sy >= a.h) continue; const size_t j = (size_t)((sy * a.w + sx) * 3); float c[3], al = 255; for (int i = 0; i < 3; i++) c[i] = (float)a.p[j + (size_t)i];
        if (how == FRONT) { al = 255.0f - (float)(sy < other->h && sx < other->w ? other->p[(size_t)((sy * other->w + sx) * 3)] : 0); for (auto &v : c) v *= al / 255; } else if (how == MORE) { for (int i = 0; i < 3; i++) c[i] = juce::jlimit(0.0f, 255.0f, 1.7f * ((float)a.p[j + (size_t)i] - (float)other->p[j + (size_t)i] - 3)); al = juce::jmax(c[0], c[1], c[2]); }
        float k = 1; if (feather > 0) { k = juce::jlimit(0.0f, 1.0f, (float)juce::jmin(juce::jmin(x, r.getWidth() - 1 - x), juce::jmin(y, r.getHeight() - 1 - y)) / feather); k = k * k * (3 - 2 * k); }
        ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)(k * al), (uint8_t)juce::jmin(k * al, k * c[0]), (uint8_t)juce::jmin(k * al, k * c[1]), (uint8_t)juce::jmin(k * al, k * c[2]));
    }
    return im;
}
static const juce::Rectangle<int> SMOKE(440, 0, 1060, 582), SIGN(880, 0, 620, 250); constexpr int FW = 530, FH = 291, FRAMES = 96;
void Stage::fit(int w, int h, const pics::Rgb &dark, const pics::Rgb &lit, const pics::Rgb &open)
{
    const double s = (double)w / W; juce::Image out[8]; auto px = [s](juce::Rectangle<int> r) { return juce::Rectangle<int>::leftTopRightBottom(juce::roundToInt(r.getX() * s), juce::roundToInt(r.getY() * s), juce::roundToInt(r.getRight() * s), juce::roundToInt(r.getBottom() * s)); };
    pics::each(8, [&](int i) { if (i == 0) out[i] = cutOut(FRONT, dark, &open, { 0, 0, w, h }, 0); else if (i == 1) out[i] = cutOut(MORE, lit, &dark, px(SIGN), (float)(40 * s)); else if (i == 7) { pics::Rgb q; q.w = w; q.h = h; q.p.assign(dark.p.begin(), dark.p.begin() + (std::ptrdiff_t)(w * h * 3)); out[i] = pics::image(q); } else { const auto r = px(selector()); out[i] = pics::clear("sel" + juce::String(i - 2) + "_png", juce::jmax(1, r.getWidth()), juce::jmax(1, r.getHeight())); } });
    front = pics::finished(out[0]); sign = pics::finished(out[1]); wall = pics::finished(out[7]); for (int i = 0; i < 5; i++) sel[i] = pics::finished(out[i + 2]);
    if (drift.empty()) {      /* the smoke: 96 pictures of a small simulation and the light it stands in; both become a colour that is laid over the wall (tools/design/assets.py) */
        const auto a = pics::load("smoke_jpg"); drift.resize((size_t)(FW * FH * FRAMES)); { const juce::Image::BitmapData b(a, juce::Image::BitmapData::readOnly); pics::each(FRAMES, [&](int f) { const int x0 = f % 12 * FW, y0 = f / 12 * FH; for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) drift[(size_t)((f * FH + y) * FW + x)] = b.pixelStride == 1 ? *b.getPixelPointer(x0 + x, y0 + y) : b.getPixelPointer(x0 + x, y0 + y)[1]; }); }
        const auto l = pics::sized("smokelight_png", FW, FH); lamp.resize((size_t)(FW * FH * 3)); for (size_t i = 0; i < lamp.size(); i++) { const float v = (float)l.p[i] / 255; lamp[i] = v * v; } for (int i = 0; i < 256; i++) dense[i] = std::pow((float)i / 255, 1.3333f) * 1.1f;
        /* for each brightness of the wall (32 steps) what a bit of smoke adds to it: the film's curve is steep in the dark */
        auto film = [](float z) { z = 1.04f * std::pow(juce::jmax(0.0f, z), 1.10f); return 255 * std::pow(juce::jlimit(0.0f, 1.0f, (z * (2.51f * z + .03f)) / (z * (2.43f * z + .59f) + .14f)), 1 / 2.2f); }; std::vector<float> back(256); { int at_ = 0; for (int i = 0; i < 256; i++) { while (at_ < 40000 && film((float)at_ * .0001f) < (float)i) at_++; back[(size_t)i] = (float)at_ * .0001f; } }
        tone.resize(32 * 1024); for (int q = 0; q < 32; q++) { const float b = (float)q * 4, z = back[(size_t)juce::jmin(255, (int)b)]; for (int i = 0; i < 1024; i++) tone[(size_t)(q * 1024 + i)] = (uint8_t)juce::jlimit(0.0f, 255.0f, (film(z + (float)i / 1023 * 1.1f * .34f) - b) / juce::jmax(.2f, 1 - b / 255)); }
        const auto d = pics::sized("panel_jpg", W, Panel::H); back_.resize((size_t)(FW * FH)); for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) { int v = 0; for (int i = 0; i < 4; i++) v += d.p[(size_t)(((y * 2 + (i >> 1)) * W + SMOKE.getX() + x * 2 + (i & 1)) * 3 + 1)]; back_[(size_t)(y * FW + x)] = (uint8_t)juce::jmin(31, v / 16); }
        blow();
    }
    repaint();
}
void Stage::blow()
{
    const int f = (int)when % FRAMES, n = (f + 1) % FRAMES; const float q = when - std::floor(when); const uint8_t *a = &drift[(size_t)(f * FH * FW)], *b = &drift[(size_t)(n * FH * FW)], *w = back_.data(); juce::Image im(juce::Image::ARGB, FW, FH, false, juce::SoftwareImageType()); { const juce::Image::BitmapData d(im, juce::Image::BitmapData::writeOnly); const float k = 1023 / 1.1f; const float *l = lamp.data();
        for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++, a++, b++, w++, l += 3) { const float v = (dense[*a] * (1 - q) + dense[*b] * q) * k; const uint8_t *t = &tone[(size_t)*w * 1024]; auto c = [&](float z) { return t[juce::jlimit(0, 1023, (int)(v * z))]; }; const uint8_t r = c(l[0]), g = c(l[1]), u = c(l[2]); ((juce::PixelARGB *)d.getPixelPointer(x, y))->setARGB(juce::jmax(r, g, u), r, g, u); } }
    fume = pics::finished(im);
}
void Stage::pickup(int to) { to = juce::jlimit(0, 4, to); panel.proc.askPick(to); panel.set(PICKUP, (float)to); panel.say(shownAs(PICKUP, (float)to)); }
void Stage::mouseMove(const juce::MouseEvent &e) { setMouseCursor(selector().reduced(14, 8).contains(e.getPosition()) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
void Stage::mouseDown(const juce::MouseEvent &e)
{
    if (!selector().reduced(14, 8).contains(e.getPosition())) return; if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(PICKUP)); return; }
    /* the lever goes where the click is: from the neck (top right) to the bridge (bottom left) */
    const auto a = at(543, 733, .3f), b = at(506, 764, .3f), q = e.position; const float t = ((q.x - a.x) * (b.x - a.x) + (q.y - a.y) * (b.y - a.y)) / (a - b).getDistanceSquaredFromOrigin(); const int to = juce::jlimit(0, 4, juce::roundToInt(t * 4)), is = panel.proc.band->lampPick; pickup(to == is ? (is + 1) % 5 : to);
}
void Stage::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &w) { if (selector().contains(e.getPosition())) if (const int s = swtd::wheelSteps(this, w)) pickup(panel.proc.band->lampPick - s); }
void Stage::step(float dt)
{
    due += dt; if (due < 0.031f && !first) return; dt = juce::jmin(due, 0.06f); due = 0; auto &b = *panel.proc.band; float all = 0; const bool was = first; if (first) repaint(); first = false; phase += dt;
    for (int s = 0; s < 6; s++) {
        const float l = std::pow(juce::jlimit(0.0f, 1.0f, b.shown[s].loud.load() * 9.0f), 0.55f); all = juce::jmax(all, l); swing[s] += (l - swing[s]) * juce::jmin(1.0f, dt * (l > swing[s] ? 40.0f : 9.0f)); if (swing[s] < .02f) swing[s] = 0; const float f = b.shown[s].fret.load(); if (f >= 0 && l > .05f) fret[s] = f; else if (swing[s] == 0) fret[s] = -1;
        if (swing[s] > 0 || swingShown[s] > 0 || fret[s] != fretShown[s]) { const auto p = bridge(s), q = onString(s, 2); repaint(juce::Rectangle<float>(p, { (float)W, q.y }).expanded(4, 24).getSmallestIntegerContainer()); }
    }
    neon += (all - neon) * juce::jmin(1.0f, dt * (all > neon ? 14.0f : 3.0f)); if (neon < .01f) neon = 0; const float q = std::round(neon * 24) / 24; if (std::abs(q - neonShown) > 1e-4f) { neonShown = q; repaint(SIGN); } if (const int c = b.lampPick; c != selShown) { selShown = c; repaint(selector()); } juce::ignoreUnused(was);
    /* the smoke drifts while something sounds, and for a while after it */
    wind += ((all > .04f ? 1.0f : 0.0f) - wind) * juce::jmin(1.0f, dt * (all > .04f ? 1.6f : .30f)); if (wind < .02f && all <= .04f) wind = 0; waits += dt; if (wind > 0 && waits > .075f && !drift.empty()) { when = std::fmod(when + waits * 9.0f * wind, (float)FRAMES); waits = 0; blow(); repaint(SMOKE); }
}
void Stage::paint(juce::Graphics &g)
{
    if (!front.isValid()) { g.fillAll(juce::Colours::black); return; }
    const auto clip = g.getClipBounds(); g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.setOpacity(1); g.drawImage(wall, juce::Rectangle<float>(0, 0, W, H)); if (fume.isValid() && clip.intersects(SMOKE)) { g.drawImage(fume, SMOKE.toFloat()); g.drawImage(front, juce::Rectangle<float>(0, 0, W, H)); }
    if (neonShown > 0 && clip.intersects(SIGN)) { g.setOpacity(juce::jmin(1.0f, neonShown)); g.drawImage(sign, SIGN.toFloat()); g.setOpacity(1); }
    if (const auto r = selector(); clip.intersects(r)) { g.setOpacity(1); if (const auto &im = sel[juce::jlimit(0, 4, panel.proc.band->lampPick.load())]; im.isValid()) g.drawImage(im, r.toFloat()); }
    for (int s = 0; s < 6; s++) {      /* a sounding string is a blur between the bridge and the finger */
        swingShown[s] = swing[s]; fretShown[s] = fret[s]; if (swing[s] <= 0 || fret[s] < 0) continue; const auto p = bridge(s), q = onString(s, fret[s] < .5f ? 0.0f : fret[s]); const float amp = swing[s] * (4.4f - .42f * (float)s), wob = std::sin(phase * (31 + 7 * (float)s)) * .35f;
        for (int k = -3; k <= 3; k++) { const float o = amp * ((float)k / 3 * .9f + wob * .3f); juce::Path c; c.startNewSubPath(p); const auto m = (p + q) * .5f; c.quadraticTo(m.x, m.y + 2 * o, q.x, q.y); g.setColour(Colour(0xfff4ead6).withAlpha((std::abs(k) == 3 ? .30f : .13f) * juce::jmin(1.0f, .35f + swing[s]))); g.strokePath(c, juce::PathStrokeType(1.5f - .12f * (float)s)); }
        if (fret[s] >= .5f) { const auto a = onString(s, fret[s]), b = onString(s, juce::jmax(0.0f, fret[s] - 1)); const auto f = a + (b - a) * .42f; if (f.x < (float)W + 20) { const float r = 21, l = juce::jmin(1.0f, swing[s] * 1.5f); juce::ColourGradient h(EMBER.withAlpha(.85f * l), f.x, f.y, EMBER.withAlpha(0.f), f.x + r, f.y, true); h.addColour(.30, EMBER.withAlpha(.52f * l)); h.addColour(.62, EMBER.withAlpha(.14f * l)); g.setGradientFill(h); g.fillEllipse(f.x - r, f.y - r, 2 * r, 2 * r); juce::ColourGradient in(HOT.withAlpha(.95f * l), f.x, f.y, EMBER.withAlpha(0.f), f.x + 7, f.y, true); g.setGradientFill(in); g.fillEllipse(f.x - 7, f.y - 7, 14, 14); } }
    }
}

Panel::Panel(GuitarProcessor &p) : proc(p), stage(*this), steps(*this)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    stage.setBounds(0, 0, W, BOARD); addAndMakeVisible(stage);
    auto knob = [&](int pr, juce::Point<float> c, float k, int i) { auto *q = controls.add(new Control(*this, pr, k, i)); const int s = k < 1 ? 84 : 140; q->setBounds(juce::roundToInt(c.x) - s / 2, juce::roundToInt(c.y) - s / 2, s, s); addAndMakeVisible(q); };
    { int i = 0; for (int pr : { VOL, TONE, MUTE }) { knob(pr, pt(places::GKNOB[i]), .5f, i); i++; } } for (int i = 0; i < 16; i++) knob(rowK[i], pt(places::KNOB[i]), 1, i);
    { const auto m = pics::load("fader_png"); const int w = m.getWidth() / 2; for (int i = 0; i < 2; i++) cap[i] = pics::finished(m.getClippedImage({ i * w, 0, w, m.getHeight() }).createCopy()); auto *q = controls.add(new Control(*this, SHADE, 2, 16)); q->setBounds(place(RAIL)); addAndMakeVisible(q); }      /* (it lies above DRIVE) */
    auto pad = [&](Pad::Kind kd, int i, int piece) { auto *q = pads.add(new Pad(*this, kd, i)); q->setBounds(place(piece)); addAndMakeVisible(q); };
    for (int i : { 0, 1, 4 }) pad(Pad::PLAY, i, BLOCK + i); for (int i = 0; i < 2; i++) pad(Pad::COIL, i, BLOCK + 2 + i); for (int i = 0; i < 7; i++) pad(Pad::LOW, i, BLOCK + 5 + i); pad(Pad::HAND, 0, FRAME); for (int i = 0; i < 4; i++) pad(Pad::SLOT, i, FRAME + 1 + i);
    { int i = 0; for (int pr : { TWICE, SOLO, MPE, SPREAD, LOWKEYS }) { auto *a = lamps.add(new Lamp(*this, pr)); a->setBounds(LAMPX - 20, LAMPY[i++] - 14, pr == TWICE || pr == SPREAD ? 118 : pr == LOWKEYS ? 126 : 90, 28); addAndMakeVisible(a); } { auto *a = lamps.add(new Lamp(*this, HOLD)); a->setBounds(HOLDX - 18, LAMPY[4] - 14, 84, 28); addAndMakeVisible(a); } for (int pr : { SYNC, MONO }) { auto *a = lamps.add(new Lamp(*this, pr)); a->setBounds(pr == SYNC ? 767 : 1115, 650, 70, 24); addAndMakeVisible(a); } }
    steps.setBounds(791, 432, 682, 34); addAndMakeVisible(steps);
    for (int i = 0; i < 3; i++) { auto *q = words.add(new Words(*this, i == 2 ? ECHO : i ? SPEED : SHAPE)); if (i == 2) q->setBounds(832, 793, 54, 24); else q->setBounds(1341, i ? 504 : 466, 132, 29); addAndMakeVisible(q); }
    help.withManual(kManual, "MOLLOCH"); help.setBounds(1382, 817, 28, 28); addAndMakeVisible(help); kofi.setBounds(1420, 817, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(3, 4)); entry.setFont(font(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", EMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff120a06)); entry.setColour(juce::TextEditor::outlineColourId, EMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, EMBER); entry.setColour(juce::TextEditor::textColourId, INK); entry.setColour(juce::TextEditor::highlightColourId, EMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry);
    startTimerHz(60);
}
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (auto &q : GROUPS) { const int z = q.row * 8; const float x = places::KNOB[q.from + z].x - (q.row && q.from == 0 ? 90.0f : 72.0f), w = places::KNOB[q.to + z].x + 72 - x, y = TITLE[q.row]; v.push_back({ { x, y - 11, w, q.row ? 152.0f : 134.0f }, juce::Rectangle<float>(x, y - 9, w, 18).withSizeKeepingCentre(100, 18) }); } return v;
}
juce::Rectangle<int> Panel::place(int i)
{
    auto box = [](places::At a, int w, int h) { return juce::Rectangle<int>(juce::roundToInt(a.x) - w / 2, juce::roundToInt(a.y) - h / 2, w, h); };
    return i < FRAME ? box(places::BLOCK[i], 122, 62) : i < STEP ? box(places::FRAME[i - FRAME], 118, 84) : i < LAMP ? box({ places::STEP0 + places::STEPX * (float)(i - STEP), places::STEPY }, 20, 30) : i < LAMP + 5 ? box({ (float)LAMPX, (float)LAMPY[i - LAMP] }, 34, 28) : i == LAMP + 7 ? box({ (float)HOLDX, (float)LAMPY[4] }, 34, 28) : i < DIAL ? box(places::MINI[i - LAMP - 5], 30, 24) : i < RAIL ? box(places::KNOB[i - DIAL], 140, 140) : juce::Rectangle<int>::leftTopRightBottom(3, 806, 51, 940);
}
void Panel::shine(juce::Graphics &g, const juce::Component &c, int i, float o) const { const auto &im = look().piece[i]; if (o <= 0.004f || !im.isValid()) return; g.setOpacity(juce::jmin(1.0f, o)); g.drawImage(im, (place(i) - c.getPosition()).toFloat()); g.setOpacity(1); }
void Panel::fit(double s, double near)
{
    bool changed = zoomed != (near > 0); zoomed = near > 0; near = juce::jmin(near, 2.0);
    if (std::abs(s - plain.px) > 1e-4) { make(plain, s, true); changed = true; } if (zoomed && near <= s) near = s;
    if (zoomed && std::abs(near - closer.px) > 1e-4) { make(closer, near, false); changed = true; } if (changed) repaint();
}
void Panel::make(Look &l, double s, bool guitar)
{
    const int w = juce::jmax(1, juce::roundToInt(W * s)), h = juce::jmax(1, juce::roundToInt(H * s)), hs = juce::jmax(1, juce::roundToInt(BOARD * s)); l.px = s; pics::Rgb a[3]; pics::each(3, [&](int i) { a[i] = i < 2 ? pics::sized(i ? "lit_jpg" : "panel_jpg", w, h) : pics::sized("ground_png", w, hs); });
    l.dark = pics::finished(pics::image(a[0])); juce::Image out[PIECES];
    pics::each(PIECES, [&](int i) { const auto r = place(i); const auto q = juce::Rectangle<int>::leftTopRightBottom(juce::roundToInt(r.getX() * s), juce::roundToInt(r.getY() * s), juce::roundToInt(r.getRight() * s), juce::roundToInt(r.getBottom() * s)).withSize(i < DIAL || i == RAIL ? juce::roundToInt(r.getRight() * s) - juce::roundToInt(r.getX() * s) : juce::roundToInt(140 * s), i < DIAL || i == RAIL ? juce::roundToInt(r.getBottom() * s) - juce::roundToInt(r.getY() * s) : juce::roundToInt(140 * s)); /* (all rings the same size: they share the map below) */ out[i] = cutOut(PIECE, a[1], nullptr, q, (float)((i < FRAME ? 4 : i < STEP ? 7 : i < LAMP ? 6 : i < DIAL ? 7 : i < RAIL ? 16 : 15) * s)); });
    for (int i = 0; i < PIECES; i++) if (i < DIAL) l.piece[i] = pics::finished(out[i]); else if (i < RAIL) l.coil[i - DIAL] = out[i]; else l.rail = pics::finished(out[i]);
    { const int cw = out[DIAL].getWidth(), ch = out[DIAL].getHeight(); l.turn.resize((size_t)(cw * ch)); l.far.resize(l.turn.size()); size_t n = 0; for (int y = 0; y < ch; y++) for (int x = 0; x < cw; x++, n++) { const float u = ((float)x + .5f) / (float)cw * 140 - 70, v = ((float)y + .5f) / (float)ch * 140 - 70; float a = std::atan2(u, -v) * 57.29578f - FROM; if (a > 315) a -= 360; if (a < -45) a += 360; l.turn[n] = a; l.far[n] = std::sqrt(u * u + v * v); } }
 if (guitar) stage.fit(w, hs, a[0], a[1], a[2]);
}
void Panel::paint(juce::Graphics &g)
{
    g.fillAll(juce::Colours::black); if (const auto &d = look().dark; d.isValid()) { juce::Graphics::ScopedSaveState k(g); g.reduceClipRegion(0, BOARD - 14, W, H - BOARD + 14); g.drawImage(d, juce::Rectangle<float>(0, 0, W, H)); }
    const juce::String t = shown >= 0 ? juce::String(DEF[shown].name) + "  " + text(shown) : note.isNotEmpty() ? note : !proc.loaded() ? juce::String("LOADING") : soundName(); const auto r = DISPLAY.toFloat();
    { auto f = font(19, .04f); if (const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 4; w > room) f = f.withHeight(juce::jmax(12.0f, 19 * room / w)); g.setFont(f); } glowText(g, t, NAME.toFloat(), INK);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(EMBER.withAlpha(0.95f)); g.fillPath(p); }; arrow(PREV, -1); arrow(NEXT, 1);
    { const auto b = SAVE.toFloat().reduced(1); g.setColour(Colour(0xff0a0908).withAlpha(.72f)); g.fillRoundedRectangle(b, 5); g.setColour(CREAM.withAlpha(.80f)); g.drawRoundedRectangle(b, 5, 1.2f); g.setFont(font(14.5f, .08f)); g.setColour(CREAM); g.drawText(entry.isVisible() ? "OK" : "SAVE", b, juce::Justification::centred, false); }
    { juce::Graphics::ScopedSaveState s(g); juce::Path c; c.addRoundedRectangle(r, 4); g.reduceClipRegion(c); g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(0.09f), r.getX() + 40, r.getY(), juce::Colours::transparentWhite, r.getX() + 72, r.getBottom() + 6, false)); g.fillRect(r); }
}
juce::String Panel::text(int p) const { return p == RATE && proc.value(SYNC) > .5f ? juce::String(SWAYS[swayBeat(proc.value(RATE))].name) : shownAs(p, proc.value(p)); }
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::set(int p, float v) { auto *q = proc.param(p); const float to = q->convertTo0to1(v); if (std::abs(to - q->getValue()) < 1e-6f) return; swtd::gestureTouch(this, q); q->setValueNotifyingHost(to); }
void Panel::turn(juce::Component *who, int p, int n) { if (n == 0) return; juce::ignoreUnused(who); const int v = juce::jlimit(0, (int)DEF[p].hi, proc.choice(p) + n); set(p, (float)v); say(shownAs(p, (float)v)); }
void Panel::list(juce::Component &c, int p)
{
    juce::PopupMenu m; for (int i = 0; i <= (int)DEF[p].hi; i++) m.addItem(i + 1, shownAs(p, (float)i), true, proc.choice(p) == i); juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&c), [me, p](int r) { if (me != nullptr && r > 0) { me->set(p, (float)(r - 1)); me->say(shownAs(p, (float)(r - 1))); } });
}
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY); if (keep) say(userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED");
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]); else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY); else if (r == ASK) me->askName();
        else if (r == OVER) me->say(userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"); else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto q = e.getPosition(); if (SAVE.contains(q)) { if (entry.isVisible()) done(true); else askName(); } else if (PREV.contains(q)) step(-1); else if (NEXT.contains(q)) step(1); else if (DISPLAY.contains(q)) menu(); else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver(); g.setColour(Colour(0xff080b0a).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(CREAM.withAlpha(over ? 1.0f : 0.85f)); g.drawEllipse(c.reduced(0.6f), 1.3f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Coffee::paint(juce::Graphics &g) { swtd::KofiButton::paint(g); }
void Panel::tick(float dt)
{
    if (proc.ear.tell.exchange(false)) { proc.param(MPE)->setValueNotifyingHost(1.0f); say("MPE   ON"); }      /* an MPE keyboard was noticed */
    stage.step(dt); for (auto *k : pads) k->tick(dt); for (auto *k : lamps) k->tick(dt); for (auto *k : words) k->tick(); steps.tick();
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (const auto now = proc.loaded() ? soundName() : juce::String("LOADING"); seen != now) { seen = now; repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

GuitarEditor::GuitarEditor(GuitarProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, EMBER, EMBER), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "molloch", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<Pad *>(&c)) f.label = b->kind == Pad::PLAY ? shownAs(ART, (float)wayOf(b->which)) : b->kind == Pad::COIL ? juce::String(b->which ? "BRIDGE" : "NECK") : b->kind == Pad::LOW ? juce::String(Pad::lowName(b->which)) : b->kind == Pad::HAND ? "PATTERN" : "THE FOUR PATTERNS";
        else if (auto *a = dynamic_cast<Lamp *>(&c)) f.label = DEF[a->param].name; else if (auto *w = dynamic_cast<Words *>(&c)) f.label = DEF[w->param].name;
        else if (&c == &panel.stage) f.label = Stage::selector().reduced(14, 8).contains(at) ? "PICKUP" : ""; else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("MOLLOCH", false);
    if (welcome::pending("MOLLOCH")) {
        welcome::Card::Info i; i.plugin = "MOLLOCH"; i.title = "Molloch"; i.signature = { "LAST CALL", "DROWNED", "UNDERTOW" }; i.glow = EMBER;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<GuitarEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
GuitarEditor::~GuitarEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double GuitarEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void GuitarEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
void GuitarEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
