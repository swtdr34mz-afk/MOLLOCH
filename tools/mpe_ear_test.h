#pragma once
/* What an Osmose sends while the MPE lamp is off (range 48, a channel for every finger), and what ordinary keyboards send.
   bent(p, note): semitones the string of a held key is bent; dot(p, note): the fret its finger is drawn at. */
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

template <class P, class Bent, class Dot, class Ok> void mpeEarTest(const int MPE, const int (&n)[4], Bent bent, Dot dot, Ok ok)
{
    using MM = juce::MidiMessage; auto run = [](P &p, double s, std::initializer_list<MM> l) { juce::MidiBuffer m; for (auto &q : l) m.addEvent(q, 0); juce::AudioBuffer<float> b(2, 256); for (int i = 0; i < s * 48000 / 256; i++) { p.processBlock(b, m); m.clear(); } };
    auto make = [&] { auto p = std::make_unique<P>(); p->setPlayConfigDetails(0, 2, 48000, 256); p->prepareToPlay(48000, 256); p->setNonRealtime(true); run(*p, .05, {}); p->setNonRealtime(false); return p; };
    auto on = [](int c, int k) { return MM::noteOn(c, k, .8f); }; auto off = [](int c, int k) { return MM::noteOff(c, k); }; auto side = [](int c, double semis) { return MM::pitchWheel(c, 8192 + (int)std::lround(semis * 8192 / 48)); };
    auto near = [](double a, double b) { return std::abs(a - b) < .06; }; auto lamp = [&](P &p, bool v) { p.param(MPE)->setValueNotifyingHost(v ? 1.f : 0.f); }; auto show = [](double v) { return juce::String(v, 2); };
    /* two fingers at once, both wiggled sideways: the first one too, which was down before anything was noticed */
    for (int way = 0; way < 2; way++) {      /* the bend before the key (Osmose) or only afterwards (what a host leaves of it) */
        auto p = make(); if (way == 0) run(*p, .3, { side(2, 0), MM::channelPressureChange(2, 20), on(2, n[0]) }); else run(*p, .3, { on(2, n[0]) });
        if (way == 0) run(*p, .3, { side(3, 0), MM::channelPressureChange(3, 20), on(3, n[1]) }); else run(*p, .3, { on(3, n[1]) }); const double d0 = dot(*p, n[0]), d1 = dot(*p, n[1]);
        run(*p, .3, { side(2, 1), side(3, -.5) }); const double a = bent(*p, n[0]), b = bent(*p, n[1]), e = dot(*p, n[0]) - d0, f = dot(*p, n[1]) - d1; ok(p->mpe() && near(a, 1) && near(b, -.5) && near(e, 1) && near(f, -.5), juce::String("MPE noticed, ") + (way ? "two fingers, bent later: " : "two fingers: ") + show(a) + " / " + show(b) + ", drawn " + show(e) + " / " + show(f));
        run(*p, .5, { off(2, n[0]), off(3, n[1]) }); ok(bent(*p, n[0]) > 90 && bent(*p, n[1]) > 90, "and both keys let go"); }
    /* a melody, one finger after the other */
    { auto p = make(); for (int i = 0; i < 3; i++) { run(*p, .2, { side(2 + i, 0), on(2 + i, n[i]) }); if (i < 2) run(*p, .1, { off(2 + i, n[i]) }); } run(*p, .3, { side(4, 1) }); const double a = bent(*p, n[2]); ok(p->mpe() && near(a, 1), "MPE noticed in a melody: " + show(a)); }
    /* the keyboard says so itself */
    { auto p = make(); run(*p, .05, { MM::controllerEvent(1, 101, 0), MM::controllerEvent(1, 100, 6), MM::controllerEvent(1, 6, 15) }); run(*p, .3, { on(2, n[0]) }); run(*p, .3, { side(2, 1) }); ok(p->mpe() && near(bent(*p, n[0]), 1), "MPE announced by the keyboard: from the first note on, " + show(bent(*p, n[0]))); }
    /* ordinary keyboards, on any channel: the wheel stays at 2 semitones for all */
    for (int c : { 1, 5, 16 }) { auto p = make(); for (int i = 0; i < 8; i++) { run(*p, .05, { on(c, n[i & 3]), MM::channelPressureChange(c, 60), MM::controllerEvent(c, 74, i * 9), MM::controllerEvent(c, 1, 0), MM::pitchWheel(c, 8192 + 900 * i) }); run(*p, .05, { off(c, n[i & 3]) }); } run(*p, .3, { MM::controllerEvent(c, 101, 0), MM::controllerEvent(c, 100, 0), MM::controllerEvent(c, 6, 2), MM::channelPressureChange(c, 0), MM::pitchWheel(c, 8192), on(c, n[0]), on(c, n[1]) }); const double d = dot(*p, n[0]); run(*p, .3, { MM::pitchWheel(c, 8192 + 4096) }); const double a = bent(*p, n[0]), b = bent(*p, n[1]), e = dot(*p, n[0]) - d; ok(!p->mpe() && near(a, 1) && near(b, 1) && near(e, 1), "an ordinary keyboard on channel " + juce::String(c) + " is left alone: " + show(a) + " / " + show(b) + ", drawn " + show(e)); }
    auto osmose = [&](P &p) { run(p, .2, { side(2, 0), on(2, n[0]) }); run(p, .2, { side(3, 0), on(3, n[1]) }); run(p, .3, { side(2, 1) }); const double a = bent(p, n[0]); run(p, .3, { off(2, n[0]), off(3, n[1]), side(2, 0) }); return a; };
    /* off is off, also in the project; noticed is noticed, also in the project; an old project keeps what it had */
    { auto p = make(); osmose(*p); lamp(*p, true); lamp(*p, false); const double a = osmose(*p); juce::MemoryBlock m; p->getStateInformation(m); auto q = make(); q->setStateInformation(m.getData(), (int)m.getSize()); const double b = osmose(*q); ok(!p->mpe() && !q->mpe() && a < .1 && b < .1, "MPE switched off by hand stays off, also in the saved project"); lamp(*q, true); ok(near(osmose(*q), 1), "and can be switched on again"); }
    { auto p = make(); osmose(*p); juce::MemoryBlock m; p->getStateInformation(m); auto q = make(); q->setStateInformation(m.getData(), (int)m.getSize()); ok(q->value(MPE) > .5f, "noticed while the window was closed: the saved project has the lamp on");
      auto r = make(); r->getStateInformation(m); q = make(); q->setStateInformation(m.getData(), (int)m.getSize()); ok(near(osmose(*q), 1), "a saved project without MPE still notices it");
      if (auto x = juce::AudioProcessor::getXmlFromBinary(m.getData(), (int)m.getSize())) { x->removeAttribute("mpeEar"); juce::AudioProcessor::copyXmlToBinary(*x, m); } q = make(); q->setStateInformation(m.getData(), (int)m.getSize()); ok(osmose(*q) < .1 && !q->mpe(), "a project from before this sounds as it did"); }
    /* the window tells the lamp */
    { auto p = make(); std::unique_ptr<juce::AudioProcessorEditor> e(p->createEditor()); osmose(*p); juce::MessageManager::getInstance()->runDispatchLoopUntil(300); ok(p->value(MPE) > .5f, "the lamp goes on by itself"); lamp(*p, false); run(*p, .05, {}); juce::MessageManager::getInstance()->runDispatchLoopUntil(200); ok(!p->mpe() && p->value(MPE) < .5f, "and off when it is clicked"); }
}
