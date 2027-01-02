#pragma once
/* Notices by itself that an MPE keyboard is playing (Osmose, Seaboard, LinnStrument ...) and switches MPE on.
   Such a keyboard gives every finger a channel of its own among 2 to 16 and bends on it. With MPE off its bends, made for a
   range of 48, are heard as a 24th of what the finger does: nothing. An ordinary keyboard stays on one channel, whichever it is.
   Who switches MPE off keeps it off, for good in this project; a project from before this keeps what it was saved with. */
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace swtd {
class MpeEar : public juce::AudioProcessorValueTreeState::Listener
{
public:
    std::atomic<bool> found { false }, tell { false };      /* tell: the parameter (and with it the lamp) does not know yet */
    float bend[17] {}; int note[17] {};                     /* what the fingers did before it was noticed: -1 to 1, and the key each one holds (-1: none) */
    MpeEar() { forget(); }

    /* audio thread, every message from outside before it is played: true in the moment it is noticed */
    bool hear(const juce::MidiMessage &m, bool on)
    {
        const int c = juce::jlimit(1, 16, m.getChannel());
        if (c == 1 && !m.isController()) return false;
        if (m.isPitchWheel()) { bend[c] = (float)(m.getPitchWheelValue() - 8192) / 8192.f; bent[c] = true; }
        else if (m.isNoteOn()) { note[c] = m.getNoteNumber(); struck[c] = true; }
        else if (m.isNoteOff()) { if (note[c] == m.getNoteNumber()) note[c] = -1; return false; }
        else if (m.isController()) {      /* "I play MPE": RPN 6 on channel 1 or 16, with the number of channels */
            if (c != 1 && c != 16) return false; const int n = m.getControllerNumber(), x = m.getControllerValue();
            if (n == 101) hi = x; else if (n == 100) lo = x; else if (n == 98 || n == 99) hi = lo = 127; else if (n == 6 && hi == 0 && lo == 6 && x > 0) return say(on);
            return false; }
        else return false;
        int down = 0, all = 0; for (int i = 2; i < 17; i++) if (bent[i] && struck[i]) { all++; down += note[i] >= 0; }
        return (down > 1 || all > 2) && say(on);      /* two fingers at once, or a third channel one after the other */
    }
    void begin() { loading = true; }
    void end(bool mayHear) { may = mayHear; found = tell = false; loading = false; }      /* a project was loaded */
    bool willing() const { return may; }
    void parameterChanged(const juce::String &, float v) override { if (v > .5f) was = true; else if (was.exchange(false) && !loading) { may = false; found = tell = false; } }
private:
    std::atomic<bool> may { true }, was { false }, loading { false }; bool bent[17] {}, struck[17] {}; int hi = 127, lo = 127;
    void forget() { for (int i = 0; i < 17; i++) { note[i] = -1; bend[i] = 0; bent[i] = struck[i] = false; } }
    bool say(bool on) { if (on || found || !may) return false; found = tell = true; return true; }
};
}
