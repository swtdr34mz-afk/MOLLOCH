/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace mlp;
namespace { constexpr int RING = 8192, TAP = 32, PHASE = 512; constexpr float LEVEL = .62f; }

juce::String mlp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v);
    if (p == ART) { const char *n[] = { "OPEN", "PALM MUTE", "DEAD NOTE" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == PICKUP) { const char *n[] = { "NECK", "NECK + MIDDLE", "MIDDLE", "MIDDLE + BRIDGE", "BRIDGE" }; return n[juce::jlimit(0, 4, i)]; }
    if (p == WAVE) { const char *n[] = { "SQUARE", "SAW", "TRIANGLE", "SINE" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == RATE) { const float h = swayHz(v); return juce::String(h, h < 9.95f ? 2 : 1) + " Hz"; }
    if (p == ECHO) return ECHOES[juce::jlimit(0, NECHO - 1, i)].name;
    if (p == REPEATS || p == DECAY || p == DELAY || p == HALL || p == DEPTH) { if (p == DECAY) { const float t = .7f * std::pow(26.f, v); return juce::String(t, t < 9.95f ? 1 : 0) + " s"; } return juce::String(juce::roundToInt(100 * v)) + " %"; }
    if (p >= S1 && p <= S4) return ml::PATTERNS[ml::patternFor(i)].name;
    if (p == SHAPE) return ml::SHAPES[juce::jlimit(0, ml::NSHAPE - 1, i)].name;
    if (p == SPEED) { const char *n[] = { "HALF TIME", "NORMAL", "DOUBLE TIME" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == SLOT) return juce::String(i + 1);
    if (p == PATTERN || p == TWICE || p == SOLO || p == MPE || p == SPREAD || p == SLIDE || p == LOWKEYS || p == HOLD || p == SYNC || p == MONO) return v > .5f ? "ON" : "OFF";
    if (p == SHADE) { const int d = juce::roundToInt((v - .5f) * 200); return d == 0 ? juce::String("NEUTRAL") : (d < 0 ? "DARK  " : "BRIGHT  ") + juce::String(std::abs(d)); }
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == FRET) return i == 0 ? juce::String("OPEN STRINGS") : juce::String(i);
    if (p == BASS || p == MID || p == TREBLE) { const float d = juce::roundToInt((v - .5f) * 100) * .1f; return (d > .04f ? "+" : "") + juce::String(d, 1); }
    return juce::String(1 + 9 * v, 1);      /* as on the knob */
}
juce::AudioProcessorValueTreeState::ParameterLayout GuitarProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi, p == FRET || p == WAVE ? 1.f : 0.f), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { if (p == WAVE) { for (int i = 0; i < 4; i++) if (shownAs(WAVE, (float)i).startsWithIgnoreCase(t.trim())) return (float)i; return juce::jlimit(0.f, 3.f, t.getFloatValue()); } if (p == RATE) return juce::jlimit(0.f, 1.f, std::log(juce::jmax(.1f, t.getFloatValue()) / .1f) / std::log(200.f)); if (p == DECAY) return juce::jlimit(0.f, 1.f, std::log(juce::jmax(.7f, t.getFloatValue()) / .7f) / std::log(26.f)); if (p == REPEATS || p == DELAY || p == HALL || p == DEPTH) return t.getFloatValue() / 100;
                if (p == SHADE) { const float d = std::abs(t.getFloatValue()) + (float)t.retainCharacters("0123456789.").getFloatValue() * (t.getFloatValue() == 0 ? 1.f : 0.f); return juce::jlimit(0.f, 1.f, .5f + (t.containsIgnoreCase("D") || t.contains("-") ? -d : d) / 200); }
                return p == VOL || p == FRET ? t.getFloatValue() : p == BASS || p == MID || p == TREBLE ? .5f + .1f * t.getFloatValue() : (t.getFloatValue() - 1) / 9; })));
    }
    return l;
}
GuitarProcessor::GuitarProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "MOLLOCH", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); } apvts.addParameterListener("mpe", &ear);
    band = std::make_unique<ml::Band>(); clicks.ensureSize(2048); clicked.ensureSize(2048); strokes->need();
}
bool GuitarProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void GuitarProcessor::prepareToPlay(double sr, int)
{
    strokes->need(); made = false; band->prepare(&strokes->tank); same = std::abs(sr - 48000.0) < .5; stepBy = 48000.0 / sr; for (auto &r : ring) r.assign(RING, 0.f); wrote = 0; readAt = 0;
    const double cut = juce::jmin(1.0, sr / 48000.0) * .94; sincs.assign((PHASE + 1) * TAP, 0.f);
    for (int p = 0; p <= PHASE; p++) { double sum = 0; for (int t = 0; t < TAP; t++) { const double x = t - (TAP / 2 - 1) - (double)p / PHASE, y = juce::MathConstants<double>::pi * x * cut, w = .5 + .5 * std::cos(juce::MathConstants<double>::pi * juce::jlimit(-1.0, 1.0, x / (TAP / 2))); const double v = (std::abs(y) < 1e-9 ? 1.0 : std::sin(y) / y) * w; sincs[(size_t)(p * TAP + t)] = (float)v; sum += v; } for (int t = 0; t < TAP; t++) sincs[(size_t)(p * TAP + t)] /= (float)sum; }
    guard.prepare((float)sr, .74f); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); artWas = slotWas = pickWas = -1; asleep = 1 << 20; lowKeys = 0;
    setLatencySamples((int)(sr * .002) + (same ? 0 : (int)(TAP / 2 / stepBy))); controls();
}
void GuitarProcessor::controls()
{
    auto &k = band->k; k.tone = value(TONE); k.decay = 1 - value(MUTE); k.fret = value(FRET); k.noise = value(NOISE); k.vib = value(VIB); k.human = value(HUMAN); k.swing = value(SWING); k.drive = value(DRIVE); k.shade = value(SHADE); k.bass = value(BASS); k.mid = value(MID); k.treble = value(TREBLE); k.delay = value(DELAY); k.repeats = value(REPEATS); k.hall = value(HALL); k.plate = value(DECAY); k.echoBeats = ECHOES[choice(ECHO)].beats; k.swayRate = swayHz(value(RATE)); k.swayBeats = value(SYNC) > .5f ? SWAYS[swayBeat(value(RATE))].beats : 0; k.swayDepth = value(DEPTH); k.swayWave = choice(WAVE); k.swayMono = value(MONO) > .5f;
    for (int i = 0; i < 4; i++) k.slot[i] = choice(S1 + i); k.shape = choice(SHAPE); k.speed = choice(SPEED); k.twice = value(TWICE) > .5f; k.solo = value(SOLO) > .5f; k.spread = value(SPREAD) > .5f; k.slide = value(SLIDE) > .5f; k.hold = value(HOLD) > .5f; k.mpe = mpe(); if (const bool on = value(PATTERN) > .5f; on != k.pattern) { k.pattern = on; band->patternSwitched(); }
    const int a = WAYS[choice(ART)], s = choice(SLOT), aa = artAsk.exchange(-1), sa = slotAsk.exchange(-1); if (a != artWas) { artWas = a; band->playAs(a); } if (aa >= 0) band->playAs(aa); const int pk = choice(PICKUP), pa = pickAsk.exchange(-1); if (pk != pickWas) { pickWas = pk; band->pickAs(pk); } if (pa >= 0) band->pickAs(pa); if (s != slotWas) { slotWas = s; k.slotNow = s; } if (sa >= 0) k.slotNow = sa; band->bpm = bpm; band->knobs();
}
/* 64 more samples of the guitarists */
void GuitarProcessor::more()
{
    float L[ml::Q], R[ml::Q]; controls(); band->rolling = rolling; band->ppq = ppq0 + ((double)wrote - read0) / 48000.0 * bpm / 60.0; if (made && (band->any || band->nf > 0 || band->na > 0)) asleep = 0; else if (asleep < 1 << 20) { asleep++; if (asleep > 1500 && asleep < 1 << 19 && (asleep & 255) == 0 && band->behind.left() < 2e-5f) asleep = 1 << 19; }      /* the echoes and the plate ring out first, however long they take */
    if (!made || asleep >= 1 << 19 || asleep > 750 * 60) { std::fill(L, L + ml::Q, 0.f); std::fill(R, R + ml::Q, 0.f); if (made) band->idleStep(); band->behind.time = band->behind.timeTo; } else band->render(L, R);
    for (int i = 0; i < ml::Q; i++) { const auto k = (size_t)((wrote + i) & (RING - 1)); ring[0][k] = L[i] * LEVEL; ring[1][k] = R[i] * LEVEL; if (!std::isfinite(L[i]) || !std::isfinite(R[i])) { ring[0][k] = ring[1][k] = 0; asleep = -1; } }
    wrote += ml::Q; if (asleep < 0) { band->prepare(&strokes->tank); asleep = 0; }
}
/* an MPE keyboard was noticed while MPE was off: every finger that is down gets its own string, and its bend with it */
void GuitarProcessor::mpeFound()
{
    if (!made) return; auto &b = *band; b.wheelBend(0); b.press = 0; for (int c = 2; c < 17; c++) { b.bend(c, 48 * ear.bend[c]); if (ear.note[c] >= 0) b.fingerOn(ear.note[c], c); }
}
void GuitarProcessor::handle(const juce::MidiMessage &m)
{
    if (!made) return; auto &b = *band; const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = mpe() && ch > 1;
    auto lamp = [&](int n, bool d) { if (n == ml::K_SCRAPE) n = ml::K_SCRATCH; const int at = n >= ml::K_OPEN && n < ml::K_END ? n - ml::K_OPEN : n >= ml::K_PAT && n < ml::K_PAT + 4 ? 12 + n - ml::K_PAT : -1; if (at >= 0) { const int bit = 1 << at; lowKeys = d ? lowKeys | bit : lowKeys & ~bit; } };
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); if (tuning.skips(n)) return; asleep = 0; if (own) b.bendAt(ch); b.on(n, m.getFloatVelocity(), own ? ch : 1); lamp(n, true); }
    else if (m.isNoteOff()) { b.off(m.getNoteNumber()); lamp(m.getNoteNumber(), false); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) b.bend(ch, 48 * x); else b.wheelBend(x); }
    else if (own && m.isChannelPressure()) b.pressAt(ch, (float)m.getChannelPressureValue() / 127.f); else if (own && m.isAftertouch()) b.pressAt(ch, (float)m.getAfterTouchValue() / 127.f);
    else if (m.isChannelPressure()) b.press = (float)m.getChannelPressureValue() / 127.f; else if (m.isAftertouch()) b.press = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllSoundOff() || m.isAllNotesOff()) { b.quiet(); lowKeys = 0; }
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) { case 1: b.wheel = x; break; case 64: b.pedal(x >= .5f); break; case 65: case 68: b.slide = x >= .5f; lamp(ml::K_SLIDE, x >= .5f); break;      /* a foot switch for portamento or legato */ default: break; } }
}
void GuitarProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); tuning.update(); band->semis = tuning.semis; if (isNonRealtime() && !loaded()) strokes->wait(30000); if (!made && loaded()) { band->prepare(&strokes->tank); made = true; }
    rolling = false; if (auto *h = getPlayHead()) if (const auto p = h->getPosition()) { if (const auto t = p->getBpm()) bpm = juce::jlimit(20.0, 400.0, *t); if (p->getIsPlaying()) if (const auto q = p->getPpqPosition()) { rolling = true; ppq0 = *q; read0 = readAt; } }
    float *l = buf.getNumChannels() > 0 ? buf.getWritePointer(0) : nullptr, *r = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr; if (l == nullptr) return; const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f), kv = 1 - std::exp(-1.f / (.02f * (float)getSampleRate()));
    auto out = [&](int from, int till) {
        for (int i = from; i < till; i++) {
            float x, y; if (same) { const auto k = (juce::int64)readAt; while (wrote <= k) more(); x = ring[0][(size_t)(k & (RING - 1))]; y = ring[1][(size_t)(k & (RING - 1))]; readAt += 1; }
            else { const auto k = (juce::int64)readAt; while (wrote <= k + TAP) more(); const double f = (readAt - (double)k) * PHASE; const int p = (int)f; const float w = (float)(f - p); const float *a = &sincs[(size_t)(p * TAP)], *b = p < PHASE ? a + TAP : a; x = y = 0; for (int t = 0; t < TAP; t++) { const float c = a[t] + w * (b[t] - a[t]); const auto q = (size_t)((k + t) & (RING - 1)); x += c * ring[0][q]; y += c * ring[1][q]; } readAt += stepBy; }
            vol += (to - vol) * kv; x *= vol; y *= vol; guard.run(x, y); auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; }; x = safe(x); y = safe(y); if (r != nullptr) { l[i] = x; r[i] = y; } else l[i] = .5f * (x + y); } };
    clicked.clear(); { const juce::SpinLock::ScopedTryLockType t(clickLock); if (t.isLocked()) clicked.swapWith(clicks); } for (const auto meta : clicked) handle(meta.getMessage());
    int pos = 0; for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (ear.hear(m, value(MPE) > .5f)) mpeFound(); if (m.isNoteOn() && m.getNoteNumber() < ml::K_END && value(LOWKEYS) < .5f) continue;      /* LOW KEYS off: everything below the low C belongs to the player (letting go still counts, nothing hangs) */
        if (!midiLearn.handle(m, *this, mpe() && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n); for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
}
void GuitarProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p])); ask(WAYS[(int)v[ART]]); askSlot((int)v[SLOT]);
}
void GuitarProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); st.setProperty("mpeEar", ear.willing(), nullptr); if (ear.tell) if (auto q = st.getChildWithProperty("id", "mpe"); q.isValid()) q.setProperty("value", 1.0f, nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void GuitarProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); ear.begin(); apvts.replaceState(t); ear.end((bool)t.getProperty("mpeEar", false)); }
}
juce::AudioProcessorEditor *GuitarProcessor::createEditor() { return new GuitarEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new GuitarProcessor(); }
