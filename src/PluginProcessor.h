/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Strokes.h"
#include "guard.h"
#include "SwtdMidiLearn.h"
#include "MpeEar.h"
#include "SwtdTuning.h"

namespace mlp {
enum Param { ART, PICKUP, VOL, TONE, MUTE, FRET, NOISE, VIB, HUMAN, SWING, RATE, DEPTH, WAVE, DRIVE, BASS, MID, TREBLE, REPEATS, DELAY, DECAY, HALL, PATTERN, SLOT, S1, S2, S3, S4, SHAPE, SPEED, ECHO, SYNC, MONO, TWICE, SOLO, MPE, SPREAD, SLIDE, LOWKEYS, HOLD, SHADE, NPARAM };
/* note values: the delay's, and one sway of the tremolo with SYNC; in beats */
struct Beat { const char *name; float beats; };
inline constexpr Beat ECHOES[] = { { "1/1", 4 }, { "1/2 D", 3 }, { "1/2", 2 }, { "1/2 T", 4.f / 3 }, { "1/4 D", 1.5f }, { "1/4", 1 }, { "1/4 T", 2.f / 3 }, { "1/8 D", .75f }, { "1/8", .5f }, { "1/8 T", 1.f / 3 }, { "1/16", .25f } };
inline constexpr Beat SWAYS[] = { { "4 BARS", 16 }, { "2 BARS", 8 }, { "1 BAR", 4 }, { "1/2 D", 3 }, { "1/2", 2 }, { "1/2 T", 4.f / 3 }, { "1/4 D", 1.5f }, { "1/4", 1 }, { "1/4 T", 2.f / 3 }, { "1/8 D", .75f }, { "1/8", .5f }, { "1/8 T", 1.f / 3 }, { "1/16", .25f }, { "1/32", .125f } };
/* the ways of playing: the parameter's three, the engine's numbers for them */
inline constexpr int WAYS[] = { ml::OPEN, ml::MUTE, ml::DEAD };
inline int wayOf(int art) { return art == ml::DEAD ? 2 : art == ml::MUTE ? 1 : 0; }
inline constexpr int NECHO = 11, NSWAY = 14;
inline float swayHz(float v) { return .1f * std::pow(200.f, v); }      /* .1 to 20 Hz */
inline int swayBeat(float v) { return juce::jlimit(0, NSWAY - 1, (int)(v * NSWAY)); }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL && p != MPE && p != SLIDE && p != LOWKEYS && p != HOLD; }
inline bool isChoice(int p) { return p <= PICKUP || (p >= PATTERN && p != SHADE); }
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "art", "PLAYING", 0, 2, 0 }, { "pickup", "PICKUP", 0, 4, 4 }, { "vol", "VOLUME", -30, 12, 0 }, { "tone", "TONE", 0, 1, 1 }, { "mute", "MUTE", 0, 1, .5f },
    { "fret", "FRET", 0, 12, 5 }, { "noise", "NOISE", 0, 1, .5f }, { "vib", "VIBRATO", 0, 1, 0 }, { "human", "HUMAN", 0, 1, .5f }, { "swing", "SWING", 0, 1, 0 },
    { "rate", "RATE", 0, 1, .4346f }, { "depth", "DEPTH", 0, 1, 0 }, { "wave", "WAVE", 0, 3, 3 },
    { "drive", "DRIVE", 0, 1, 0 }, { "bass", "BASS", 0, 1, .5f }, { "mid", "MIDDLE", 0, 1, .5f }, { "treble", "TREBLE", 0, 1, .5f },
    { "repeats", "REPEATS", 0, 1, .5f }, { "delay", "DELAY", 0, 1, 0 }, { "decay", "DECAY", 0, 1, .4f }, { "hall", "HALL", 0, 1, .18f },
    { "pattern", "PATTERN", 0, 1, 0 }, { "slot", "PATTERN KEY", 0, 3, 0 }, { "slot1", "PATTERN 1", 0, ml::NPAT - 1, 0 }, { "slot2", "PATTERN 2", 0, ml::NPAT - 1, 1 }, { "slot3", "PATTERN 3", 0, ml::NPAT - 1, 2 }, { "slot4", "PATTERN 4", 0, ml::NPAT - 1, 3 },
    { "shape", "ONE KEY", 0, ml::NSHAPE - 1, 0 }, { "speed", "SPEED", 0, 2, 1 }, { "echo", "TIME", 0, NECHO - 1, 3 }, { "sync", "SYNC", 0, 1, 0 }, { "mono", "MONO", 0, 1, 1 }, { "double", "DOUBLE", 0, 1, 0 }, { "solo", "SOLO", 0, 1, 0 }, { "mpe", "MPE", 0, 1, 0 }, { "spread", "SPREAD", 0, 1, 0 }, { "slide", "SLIDE", 0, 1, 0 }, { "lowkeys", "LOW KEYS", 0, 1, 1 }, { "hold", "HOLD", 0, 1, 0 }, { "drivetone", "DRIVE TONE", 0, 1, .5f } };
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "LAST CALL", { { DRIVE, .5f }, { DELAY, .36f }, { REPEATS, .50f }, { HALL, .44f }, { DECAY, .60f }, { RATE, .60f }, { S1, 2 }, { S2, 3 }, { S3, 4 }, { S4, 0 } } },
        { "DROWNED", { { PICKUP, 0 }, { NOISE, .35f }, { VIB, .12f }, { HUMAN, .7f }, { DRIVE, .24f }, { TREBLE, .46f }, { BASS, .45f }, { DELAY, .50f }, { REPEATS, .66f }, { ECHO, 4 }, { HALL, .70f }, { DECAY, .84f }, { RATE, .28f }, { DEPTH, .22f }, { S1, 10 }, { S2, 11 }, { S3, 3 }, { S4, 7 } } },
        { "UNDERTOW", { { DRIVE, .78f }, { BASS, .56f }, { MID, .54f }, { MUTE, .58f }, { FRET, 2 }, { DELAY, .22f }, { REPEATS, .34f }, { ECHO, 7 }, { HALL, .26f }, { DECAY, .46f }, { RATE, .66f }, { S1, 12 }, { S2, 14 }, { S3, 0 }, { S4, 1 } } } };
    return p;
}
}
class GuitarProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    GuitarProcessor();
    ~GuitarProcessor() override { apvts.removeParameterListener("mpe", &ear); }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MOLLOCH"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 20.0; }
    int getNumPrograms() override { return (int)mlp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? mlp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int choice(int p) const { return juce::roundToInt(value(p)); }
    /* a way of playing or a pattern, clicked: also when a low key has switched away from what the parameter says */
    void ask(int art) { artAsk = art; } void askSlot(int s) { slotAsk = s; } void askPick(int k) { pickAsk = k; }
    void fromPanel(const juce::MidiMessage &m) { const juce::SpinLock::ScopedLockType l(clickLock); clicks.addEvent(m, 0); }      /* a low key, clicked */
    bool loaded() const { return strokes->ready(); }
    swtd::MpeEar ear; bool mpe() const { return value(mlp::MPE) > .5f || ear.found; }      /* the lamp, or an MPE keyboard that was noticed */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    float passed() const { return guard.g; }      /* what the guard lets through, 1: everything */
    std::unique_ptr<ml::Band> band; std::atomic<int> lowKeys { 0 };      /* the low keys that are down, for the picture */
    juce::SharedResourcePointer<Strokes> strokes;
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                                                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void mpeFound(); void more(); void controls();
    bool made = false; ss::Guard guard; int artWas = -1, slotWas = -1, pickWas = -1, asleep = 1 << 20; std::atomic<int> artAsk { -1 }, slotAsk { -1 }, pickAsk { -1 };
    /* the guitarists play at 48 kHz; what the host wants is read from their sound with a 32 point filter */
    std::vector<float> ring[2]; juce::int64 wrote = 0; double readAt = 0, stepBy = 1; std::vector<float> sincs; bool same = true; double ppq0 = 0, read0 = 0; bool rolling = false; double bpm = 120;
    juce::SpinLock clickLock; juce::MidiBuffer clicks, clicked; float vol = 1; juce::RangedAudioParameter *params[mlp::NPARAM] {}; std::atomic<float> *raw[mlp::NPARAM] {};
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GuitarProcessor)
};
