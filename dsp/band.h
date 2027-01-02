/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
/* The head of the guitarist: which string and fret for a key, what the low keys switch, bound notes and slides, the strumming hand; and a second guitarist who plays the same on the other side. */
#pragma once
#include "board.h"
#include "patterns.h"
namespace ml {
constexpr int Q = 64;
/* the low keys (C3 = 60) end right below the lowest string: C0 open, C#0 palm mute, D0 neck pickup, D#0 bridge pickup, E0 dead note, F0 slide, F#0 let ring, G0 stop, G#0 slide down, A0 slide up, A#0 knock, B0 strum of dead strings; B-1 the pick along a string, G-1 to A#-1 pattern 1-4 */
enum Low { K_PAT = 19, K_SCRAPE = 23, K_OPEN, K_MUTE, K_NECK, K_BRIDGE, K_DEAD, K_SLIDE, K_RING, K_STOP, K_DOWN, K_UP, K_KNOCK, K_SCRATCH, K_END };
static_assert(K_END == OPENS[0], "the switches must not lie on the lowest string");
struct Knobs { int art = OPEN, shape = 0, slot[4] = { 0, 1, 3, 6 }, slotNow = 0, speed = 1; bool pattern = false, solo = false, twice = false, mpe = false, spread = false, slide = false, hold = false; bool swayMono = true; int swayWave = 3; float swayRate = 1, swayDepth = 0, swayBeats = 0; float tone = 1, decay = .5f, fret = 5, noise = .5f, vib = 0, human = .5f, swing = 0, drive = 0, shade = .5f, gain = .2f, bass = .5f, mid = .5f, treble = .5f, delay = 0, repeats = .5f, echoBeats = 4.f / 3, hall = .2f, plate = .4f; };
struct Band {
    Tank *tank = nullptr; Guitarist g[2]; Front front[2]; Shade shade[2]; Front lone[2][NS + 1]; int rings[2][NS + 1] = {}; float share = 0, shareTo = 0, even = 1, evenTo = 1;      /* with much drive a chord is torn up by itself: every two strings make tones that belong to neither. So a share of the drive is for each string alone (and for what is no string) */
    Amp amp[2]; Behind behind; Sway sway; Rng r; Knobs k; float wheel = 0, press = 0;      /* both rock the finger */ double bpm = 120, ppq = 0; bool rolling = false; const float *semis = nullptr; float scaleWas[128] = {};      /* another scale: what each key adds */
    /* what is about to happen, the second guitarist always a little later */
    struct Act { long long t; int who, what, str, home, art, ch; double note, from; float vel; }; enum { PLUCK, HAMMER, GLIDE, DAMP, HUSH, FINGER, STRIKE, SPLIT }; static constexpr int NA = 384; Act acts[NA]; int na = 0; long long now = 0;
    struct Key { bool down = false, kept = false, in = false, line = false, chord = false; long long at = -100000; int str = -1, ch = 1, art = OPEN; float vel = 0; int order = 0; long long until = 0; } key[128]; int order = 0, lingers = 0; long long lastAt = 0;      /* line: a finger slid to it; chord: struck with two others that are still down; in: belongs to the chord of the pattern; until: let go while the finger slides, the string waits a moment for the next key */
    struct New { int note, ch; float vel; }; New fresh[NS]; int nf = 0, gather = 0; bool whole = false, glid = false; bool foot = false, slide = false, ring = false; int artNow = OPEN, artBefore = OPEN, lowHeld = -1; bool lowUsed = false; int lastKey = -1; float lastVel = 0; double lastNote = 0;
    struct Trem { bool on = false; int note = 0, str = 0, ch = 1, n = 0; float vel = 0; long long next = 0; } trem[NS];
    bool wasHeld = false, wasRolling = false; long long landAt = -100000; int struckBefore = 0;      /* a pattern that is held: when its chord began, what was struck before it */ int patHeld = -1; int stepAt = -1; double beat = 0; bool playing = false; static constexpr int NC = NS; int chord[NC] = {}, nchord = 0, oneKey = -1; bool chordNew = false; long long idle = 0; int strFor[NC] = {}, patArt = 0; int home[NS] = { 0, 1, 2, 3, 4, 5 }; int together[NS] = {}, ntog = 0; long long togAt = -100000, gripAt = -100000, came = 0;
    Shown shown[6]; int pickNow = BRIDGE; std::atomic<int> lampPick { BRIDGE }, lampStep { -1 }, lampArt { OPEN }, lampSlot { 0 }; std::atomic<float> knock { 0 }; float thump = 0, thK = .999f; Biq body[2];
    bool any = false; float dbl = 0, wide = 0; int boxed = -1; long long struck = 0;
    void prepare(Tank *t)
    {
        tank = t; for (int i = 0; i < 2; i++) { g[i].prepare(t, 1234u + 777u * (unsigned)i); front[i].prepare(); shade[i].prepare(); for (int s = 0; s <= NS; s++) { lone[i][s].prepare(); rings[i][s] = 0; } amp[i].prepare(i ? 1.05f : .97f); } behind.prepare(); sway.prepare(); body[0].set(Biq::LOW, 210, 2.2); body[1].set(Biq::BELL, 420, 3, 9); for (auto &b : body) b.clear(); r.s = 99; na = nf = 0; now = 0; scratched = togAt = gripAt = struck = landAt = -100000; lastAt = 0; ntog = 0; boxed = -1; scratchDown = false; quiet(); knobs(true);
    }
    void quiet() { for (auto &q : key) q = Key(); for (auto &q : trem) q.on = false; for (auto &q : g) { q.hush(); q.vdTo = 0; std::fill(q.pdTo, q.pdTo + 17, 0.f); } na = nf = 0; nchord = 0; playing = false; stepAt = -1; lampStep = -1; foot = slide = ring = false; lowHeld = patHeld = -1; lastKey = -1; }
    void knobs(bool all = false)
    {
        (void)all; for (int i = 0; i < 2; i++) { g[i].pickup = pickNow; g[i].decay = k.decay; g[i].noise = k.noise; if (std::fabs(front[i].tone - k.tone) > .001f) front[i].knob(k.tone); front[i].drive(k.drive); shade[i].set(k.shade, k.drive); if (shareTo > 0 || share > 0) for (auto &q : lone[i]) { if (std::fabs(q.tone - k.tone) > .001f) q.knob(k.tone); q.drive(k.drive); } amp[i].gain(k.gain - .027f * std::min(1.f, 2 * k.drive)); amp[i].m0 *= Front::loud(k.drive); amp[i].stack(k.bass, k.mid, k.treble); g[i].vdTo = std::max(std::min(1.f, std::max(wheel, press)) * .48f, k.vib * .40f); } behind.plate(k.plate); behind.echo(60 / bpm * k.echoBeats); sway.set(k.swayBeats > 0 ? (float)(bpm / 60) / k.swayBeats : k.swayRate, k.swayDepth, k.swayWave, k.swayMono); if (!k.mpe) for (auto &q : g) std::fill(q.pdTo, q.pdTo + 17, 0.f); if (!k.spread) for (auto &q : g) std::fill(q.panTo, q.panTo + NS, 0.f); if (boxed != (int)k.twice) { boxed = k.twice; amp[1].box(k.twice ? 1.05f : .97f); }
    }
    /* a share for each string alone, from the middle of DRIVE on; one note alone sounds as it always did, and a chord as loud as before */
    void apart()
    {
        const float z = std::min(1.f, std::max(0.f, (k.drive - .5f) / .25f)); shareTo = SHARE * z * z * (3 - 2 * z); if (shareTo <= 0 && share <= 0) return; float a = 0, q = 0; for (int s = 0; s < NS; s++) for (auto &w : g[0].v[s]) if (w.on) { a += w.level; q += w.level * w.level; } evenTo = q > 1e-10f ? std::sqrt(q) / a : even;
    }
    static constexpr float SHARE = .7f;
    void alone(float *x, float knock)      /* in: what both amps would get; out: the strings, each through a pedal of its own */
    {
        x[0] = x[1] = 0; for (int i = 0; i < 2; i++) { const float u = i ? dbl : 1; if (i && dbl < .001f) break; auto &q = g[i];
            for (int s = 0; s <= NS; s++) { const float in = s < NS ? q.one[s] : q.besides + (i ? 0 : knock); int &c = rings[i][s]; if (in != 0) c = 9600; else if (c == 0) { lone[i][s].wait(); continue; } else c--; const float y = lone[i][s].p(in); if (s == NS) { if (i == 0) { x[0] += y; x[1] += y; } continue; } const auto &w = q.now(s); if (i == 0) { x[0] += y * w.gl; x[1] += y * w.gr * (1 - dbl); } else x[1] += y * w.gr * u; } }
    }
    static bool ready(int a) { return a != HARM && a != TREM; }      /* this guitar has no flageolets and no tremolo picking */
    void pickAs(int p) { pickNow = std::min((int)BRIDGE, std::max((int)NECK, p)); lampPick = pickNow; for (auto &q : g) q.pickup = pickNow; }
    void playAs(int a) { if (!ready(a)) a = OPEN; artNow = artBefore = a; lampArt = a; }
    void patternSwitched() { for (auto &q : key) if (q.down) { if (q.str >= 0) both(0, DAMP, q.str, 0, 1.f); q.str = -1; } for (auto &t : trem) t.on = false; chordNew = true; }
    /* the pitch wheel bends; while the hand strums it is how hard it hits */
    void wheelBend(float x) { if (pattern()) { bendForce = x; x = 0; } else bendForce = 0; for (auto &q : g) for (int c = 0; c < 2; c++) q.bend[c] = 2 * x; }
    void bend(int ch, float x) { for (auto &q : g) q.bend[ch] = x; }
    /* MPE: a key pressed harder rocks its own string; the first bit of the way is only a finger that lies on the key */
    void fingerOn(int n, int ch)      /* the key n, which is down, is played on this channel: so are its string and what is still on its way there */
    {
        for (int i = 0; i < nf; i++) if (fresh[i].note == n) fresh[i].ch = ch; auto &q = key[n]; if (!q.down) return; q.ch = ch; const int s = q.str; if (s < 0) return;
        for (auto &o : g) o.now(s).ch = ch; if (trem[s].on) trem[s].ch = ch; for (int i = 0; i < na; i++) if (acts[i].str == s && acts[i].what <= GLIDE) acts[i].ch = ch;
    }
    void pressAt(int ch, float x) { for (auto &q : g) q.pdTo[ch] = .48f * std::max(0.f, (x - .06f) / .94f); }
    void bendAt(int ch) { for (auto &q : g) { q.bendNow[ch] = q.bend[ch]; q.press[ch].still((int)(SR * .10)); } }      /* a new note starts where its finger already is */
    void idleStep() { now += Q; for (auto &q : shown) { q.loud = 0; q.fret = -1; } if (!pattern()) lampStep = -1; lampSlot = k.slotNow; }
    double tuned(int n) const { return n + (semis ? semis[n & 127] : 0.); }
    void act(int who, double delayMs, int what, int str, double note = 0, float vel = 0, int art = 0, double from = 0, int ch = 1)
    {
        long long t = now + (long long)(delayMs * SR / 1000);      /* a key let go before the pick has reached its string: the string is struck, then stopped; and what stops the last note never stops the next */
        for (int a = 0; a < na; a++) if (auto &o = acts[a]; o.who == who && o.str == str) { if (what == DAMP && (o.what == PLUCK || o.what == HAMMER || o.what == GLIDE || o.what == SPLIT)) t = std::max(t, o.t + 48 * 12); else if ((what == PLUCK || what == SPLIT) && o.what == DAMP) o.t = std::min(o.t, t - 1); }
        if (na >= NA) return; acts[na++] = { t, who, what, str, str < 0 ? 0 : home[str], art, ch, note, from, vel };
    }
    /* both guitarists, each in his own way */
    void both(double ms, int what, int str, double note = 0, float vel = 0, int art = 0, double from = 0, int ch = 1)
    {
        const float h = .3f + 1.4f * k.human; act(0, ms + h * 2.2 * r.u(), what, str, note, std::min(1.f, vel * (1 + .07f * h * r.b())), art, from, ch); if (k.twice) act(1, ms + 8 + h * (2 * r.u()), what, str, note, std::min(1.f, vel * (1 + .09f * h * r.b())), art, from, ch);
    }
    double open(int s) const { return OPENS[home[s]]; }
    void damp(double ms, float scale) { for (int s = 0; s < NS; s++) if (s < 6 || g[0].now(s).on || g[1].now(s).on) both(ms, DAMP, s, 0, scale); }
    /* SPREAD: the notes of a chord stand side by side, the lowest in the middle, the others in turn left and right of it */
    static float fan(int i, int n) { if (n < 2) return 0; if (n == 2) return i ? .5f : -.5f; if (i == 0) return 0; return (i & 1 ? -1.f : 1.f) * (.35f + .5f * (float)((i + 1) / 2) / (float)(n / 2)); }
    void pan(int s, float p) { if (s >= 0) for (auto &q : g) q.panTo[s] = k.spread ? p : 0.f; }
    /* what is struck within a moment is a chord; a note on its own stays in the middle */
    void fanOut(int n) { if (now - togAt > 48 * 55) ntog = 0; if (!ntog) gripAt = came; togAt = now; if (ntog < NS) together[ntog++] = n; std::sort(together, together + ntog); for (int i = 0; i < ntog; i++) pan(key[together[i]].str, fan(i, ntog)); }
    bool sliding() const { return slide || k.slide; }
    bool alive(int n) { return n >= 0 && key[n].str >= 0 && (key[n].down || key[n].until > now) && g[0].now(key[n].str).on; }
    /* what the pedal or F#0 holds, and a chord under the hand, is harmony: it goes on ringing when a finger slides out of it. Only a note that was slid to moves on */
    bool stays(int n) const { return !k.solo && !key[n].line && (foot || ring || (key[n].down && key[n].chord)); }
    bool lasts(int n) const { return !k.solo && sliding() && key[n].kept && (foot || ring) && key[n].str >= 0; }      /* its key is up, the pedal holds it */
    int lineKey = -1; long long lineAt = 0;
    /* how long the finger takes: a real hand's time, shorter if the notes come quickly or the key is struck hard */
    double way(double far, float vel) const { return std::min(Guitarist::slideTime(far) * (1.25 - .4 * vel), std::max(.026, .5 * (double)(now - lastAt) / SR)); }
    bool busy(int s, int but) const { for (int n = 0; n < 128; n++) if (n != but && (key[n].down || key[n].kept) && key[n].str == s) return true; return false; }
    bool stringFree(int s) const { for (auto &q : key) if (q.down && q.str == s) return false; return true; }
    /* a string and fret near the hand. What another key still holds is never taken away: if no string is left there, one of the ten others sounds, just like it */
    int place(double note, int art, unsigned used, int n)
    {
        if (k.solo && lastKey >= 0 && lastKey != n && key[lastKey].down && key[lastKey].str >= 0 && std::fabs(note - lastNote) <= 4) return key[lastKey].str;
        if (key[n].kept && key[n].str >= 0 && !(used >> key[n].str & 1)) return key[n].str;      /* the same note again under the pedal: the same string */
        double src = note; if (art == HARM) src = note - (note >= 76 ? 24 : note >= 69 ? 19 : 12); int b = -1, any = -1; double bs = 1e9, as = 1e9;
        for (int s = 0; s < 6; s++) {
            const double f = src - OPENS[s]; if (f < -.6 || f > FRETS + .4) continue; const auto &w = g[0].now(s); double c = art == HARM ? f : std::fabs(f - k.fret) * .8 + (f < .5 ? 1.5 : 0); if (c < as) { as = c; any = s; }
            if ((used >> s & 1) || busy(s, n)) continue; if (w.on && w.level > .002f && std::fabs(w.note - note) > .5) c += 2; if (c < bs) { bs = c; b = s; }
        }
        if (any < 0) any = note < 45 ? 0 : 5; if (b >= 0 && bs <= as + 8) return b;
        int t = -1; double ts = 1e9; for (int s = 6; s < NS; s++) { if (used >> s & 1) continue; const auto &w = g[0].now(s); double c = w.on ? 1 + w.level : 0; if (busy(s, n)) { c += 100; for (int q = 0; q < 128; q++) if (key[q].str == s) c += key[q].order * 1e-3; } if (c < ts) { ts = c; t = s; } }
        if (t < 0) return b >= 0 ? b : any; for (int q = 0; q < 128; q++) if (q != n && key[q].str == t) { key[q].str = -1; key[q].kept = false; } home[t] = any; return t;
    }
    void low(int n, bool down, float vel)
    {
        if (n < K_SCRAPE) { const int i = n - K_PAT; if (down) { patHeld = i; k.slotNow = i; lampSlot = i; } else if (patHeld == i) patHeld = -1; return; }
        if (n == K_NECK || n == K_BRIDGE) { if (down) pickAs(n == K_NECK ? NECK : BRIDGE); return; }
        if (n >= K_OPEN && n <= K_DEAD) { if (down) { artBefore = artNow; artNow = n - K_OPEN == 1 ? MUTE : n == K_DEAD ? DEAD : OPEN; lowHeld = n; lowUsed = false; } else if (lowHeld == n) { if (lowUsed) artNow = artBefore; lowHeld = -1; } lampArt = artNow; return; }      /* tapped: it stays; held while playing: only as long as it is held */
        if (n == K_SLIDE) slide = down; else if (n == K_RING) { ring = down; if (!down) release(); }
        else if (down && n == K_STOP) { damp(0, .5f); for (auto &t : trem) t.on = false; }
        else if (down && (n == K_DOWN || n == K_UP)) { for (int s = 0; s < NS; s++) if (g[0].now(s).on) { const double to = g[0].now(s).note + (n == K_UP ? 7 : -7); both(0, GLIDE, s, std::max(open(s), to), .8f); both(300, DAMP, s, 0, 1.6f); } }
        else if (down && n == K_KNOCK) { thump = .5f * vel; thK = (float)std::exp(-1 / (.045 * SR)); knock = vel; }
        else if (down && n == K_SCRATCH) { strum(now - scratched > 48 * 230 || !scratchDown, DEAD, vel, 6); scratchDown = now - scratched > 48 * 230 || !scratchDown; scratched = now; }      /* quickly one after the other: down and up */
        else if (n == K_SCRAPE && down) both(0, STRIKE, -1, 0, vel, 5);
    }
    /* keys that were let go while the pedal or F#0 held them */
    void release() { if (ring || foot) return; for (int n = 0; n < 128; n++) if (key[n].kept && key[n].until <= now) { key[n].kept = false; key[n].until = 0; if (!key[n].down && key[n].str >= 0 && stringFree(key[n].str)) { both(0, DAMP, key[n].str, 0, key[n].art == HARM ? 4.f : 1.f); } } }
    void pedal(bool d) { foot = d; if (!d) release(); }
    /* HOLD, the pedal, F#0: a pattern goes on with its chord when the keys are let go. The next key that is struck makes a new chord, of what is down at that moment: a bass key that is still held stays, one that was let go is gone */
    bool holds() const { return k.hold || foot || ring; }
    void keep(Key &q)
    {
        const bool more = now - landAt < 48 * 80; if (!more) { landAt = now; struckBefore = order; if (holds()) for (auto &o : key) if (!o.down) o.in = false; } q.in = true;
    }
    void on(int n, float vel, int ch) { if (n < 0 || n > 127) return; if (n >= K_PAT && n < K_END) { low(n, true, vel); return; } if (nf < NS) { if (nf == 0) { came = now; whole = sliding() && !k.solo && ntog > 1 && now - gripAt > 48 * 45 && alive(together[0]); gather = whole ? 26 : 4; } fresh[nf++] = { n, ch, vel }; if (whole && nf == ntog) gather = std::min(gather, 2); } }      /* fingers never land together: a chord that is about to slide waits for the whole hand, 35 ms at most */
    void off(int n)
    {
        if (n < 0 || n > 127) return; if (n >= K_PAT && n < K_END) { low(n, false, 0); return; } if (nf) { bool mine = !whole; for (int i = 0; i < nf; i++) mine |= fresh[i].note == n; if (mine) begin(); }
        auto &q = key[n]; if (!q.down) return; q.down = false; if (q.str >= 0) trem[q.str].on = trem[q.str].on && trem[q.str].note != n && trem[q.str].on; if (pattern()) { if (!holds() || (now - landAt < 48 * 160 && q.order <= struckBefore)) { q.in = false; chordNew = true; }      /* (fingers that leave the old chord only after the new one is struck) */ return; } q.in = false; if (q.str < 0) return;
        const int s = q.str; const bool sounded = n == lastKey; if (sounded) for (int back = 0, m = 0; m < 128; m++) if (key[m].down && key[m].str == s && key[m].order > back) { back = key[m].order; lastKey = m; }
        if (!stringFree(s)) { if (sounded && lastKey != n && key[lastKey].down && key[lastKey].str == s) { const bool sl = sliding() || std::fabs(tuned(lastKey) - tuned(n)) > 4.5; both(0, sl ? GLIDE : HAMMER, s, tuned(lastKey), std::max(.4f, lastVel * .7f), key[lastKey].art, sl ? way(tuned(lastKey) - tuned(n), .8f) : 0, key[lastKey].ch); lastAt = now; lastNote = tuned(lastKey); } return; }      /* pulled off to the key that is still held */
        if (ring || foot) { q.kept = true; return; } if (sliding() && q.art <= MUTE) { q.kept = true; q.until = now + 48 * 190; lingers = 1; return; } both(0, DAMP, s, 0, q.art == HARM ? 4.f : 1.f);
        if (k.solo && n == lastKey) { int back = 0, m = -1; for (int i = 0; i < 128; i++) if (key[i].down && key[i].order > back) { back = key[i].order; m = i; } if (m >= 0) { auto &h = key[m]; const double note = tuned(m); h.str = place(note, artNow, 0, m); h.art = artNow; if (artNow == TREM) trem[h.str] = { true, m, h.str, h.ch, 0, h.vel, now }; else both(0, PLUCK, h.str, note, h.vel * .8f, artNow, 0, h.ch); lastKey = m; lastNote = note; } }      /* on another string: back to the key that is still held */
    }
    double strokes() const { double best = 60 / bpm / 6; for (int d : { 3, 4, 6, 8, 12, 16 }) if (const double t = 60 / bpm / d; std::fabs(std::log(t / .085)) < std::fabs(std::log(best / .085))) best = t; return best; }      /* the tremolo's pace: the part of a beat that is nearest to a real hand's */
    bool pattern() const { return k.pattern ? lowHeld < 0 || !lowUsed : patHeld >= 0; }
    void begin()
    {
        const int n = nf; nf = 0; whole = false; std::sort(fresh, fresh + n, [](const New &a, const New &b) { return a.note < b.note; }); const int art = artNow; if (lowHeld >= 0) lowUsed = true; if (k.solo && n > 1) { fresh[0] = fresh[n - 1]; }
        const int m = k.solo ? 1 : n; if (pattern()) { for (int i = 0; i < n; i++) { auto &q = key[fresh[i].note]; keep(q); q.down = true; q.str = -1; q.vel = fresh[i].vel; q.order = ++order; q.ch = fresh[i].ch; } chordNew = true; return; }
        unsigned used = 0; if (art == DEAD && m >= 3) { float v = 0; for (int i = 0; i < m; i++) v = std::max(v, fresh[i].vel); strum(true, DEAD, v, 6); }
        /* a chord slides to the next one as a whole, finger by finger */
        if (sliding() && !ring && m > 1 && m == ntog && art <= MUTE && now - togAt > 48 * 55) {
            int from[NS]; bool all = true; for (int i = 0; i < m; i++) { const int o = together[i]; from[i] = alive(o) ? key[o].str : -1; all &= from[i] >= 0; for (int j = 0; j < i; j++) all &= from[j] != from[i]; }
            if (all) {
                for (int i = 0; i < m; i++) { const int o = together[i]; const double d = tuned(fresh[i].note) - tuned(o); if (std::fabs(d) > .01) both(0, GLIDE, from[i], tuned(fresh[i].note), fresh[i].vel, 0, way(d, fresh[i].vel)); } for (int i = 0; i < m; i++) { auto &o = key[together[i]]; if (!o.down) { o.kept = false; o.until = 0; o.str = -1; } }
                for (int i = 0; i < m; i++) { auto &q = key[fresh[i].note]; q.down = true; q.kept = false; q.until = 0; q.str = from[i]; q.ch = fresh[i].ch; q.art = art; q.vel = fresh[i].vel; q.order = ++order; lastKey = fresh[i].note; lastNote = tuned(lastKey); lastVel = q.vel; } lastAt = now; ntog = 0; for (int i = 0; i < m; i++) fanOut(fresh[i].note); glid = true; return;
            }
        }
        for (int i = 0; i < m; i++) {
            const int p = fresh[i].note; const double note = tuned(p); const float vel = fresh[i].vel; auto &q = key[p]; const bool sl = sliding(), held_ = lastKey >= 0 && lastKey != p && (alive(lastKey) || lasts(lastKey)), rest = held_ && stays(lastKey), goes = rest && lineKey >= 0 && lineKey != p && key[lineKey].line && (alive(lineKey) || lasts(lineKey)) && now - lineAt < 48 * 3000; const int src = goes ? lineKey : lastKey; const double was = goes ? tuned(lineKey) : lastNote; const bool held = held_, hand = !k.solo && held && key[lastKey].down && came - gripAt < 48 * (glid ? 25 : 45), near = m == 1 && held && !hand && (!ring || sl) && (sl || k.solo) && std::fabs(note - was) <= (sl ? 24.5 : 12.5) && art <= MUTE, bound = near && (sl || (note - open(key[src].str) > -.6 && note - open(key[src].str) < FRETS + .4)); const double ms = i * (6 + 8 * k.human) * (1.15 - .5 * vel) * (m > 6 ? 5. / (m - 1) : 1.); int s;
            if (bound && sl && rest && !goes) { s = place(note, art, 1u << key[src].str, p); both(ms, SPLIT, s, note, vel, key[src].str, way(note - was, vel)); ntog = 0; }
            else if (bound && (sl || std::fabs(note - was) > 4.5)) { s = key[src].str; both(ms, GLIDE, s, note, vel, 0, way(note - was, vel)); ntog = 0; }
            else if (bound && k.solo) { s = key[lastKey].str; both(ms, HAMMER, s, note, std::max(vel, .45f), art, 0, fresh[i].ch); }
            else {
                s = place(note, art, used, p); used |= 1u << s; if (k.solo && !ring && !foot) for (int t = 0; t < NS; t++) if (t != s) { trem[t].on = false; if (g[0].now(t).on) both(ms, DAMP, t, 0, 1.f); }      /* one note at a time */ if (n == 1 && lastNote > 0 && std::fabs(note - lastNote) > 2.5 && s < 4 && art <= MUTE) both(ms, FINGER, s, 0, (float)std::min(1., std::fabs(note - lastNote) / 9.));
                if (art == TREM) { trem[s] = { true, p, s, fresh[i].ch, 0, vel, now + (long long)(ms * 48) }; } else if (art == DEAD && m >= 3) trem[s].on = false; else { trem[s].on = false; if (art == DEAD) both(ms, STRIKE, s, 0, vel, r.u() < .5f ? 3 : 4); both(ms, PLUCK, s, note, vel, art, 0, fresh[i].ch); }
            }
            for (auto &o : key) if (&o != &q && o.str == s && !o.down) { o.str = -1; o.kept = false; o.until = 0; } if (q.str >= 0 && q.str != s && (q.down || q.kept) && !busy(q.str, p)) both(ms, DAMP, q.str, 0, 1.f);      /* the same key once more, on another string */ q.down = true; q.kept = false; q.until = 0; q.str = s; q.ch = fresh[i].ch; q.art = art; q.vel = vel; q.order = ++order; lastKey = p; lastNote = note; lastVel = vel; lastAt = now; q.line = bound && sl; q.chord = false; q.at = now; if (q.line) { lineKey = p; lineAt = now; } else { int c = 0; for (auto &o : key) c += o.down && !o.line && now - o.at < 48 * 250; if (c > 2) for (auto &o : key) if (o.down && !o.line && now - o.at < 48 * 250) o.chord = true; } if (!hand) glid = bound; fanOut(p);      /* hand: one more finger of the same chord, a string of its own even while SLIDE is on */
        }
    }
    void strum(bool down, int art, float vel, int most)
    {
        const double gap = (5 + 9 * k.human) * (1.25 - .6 * vel) * (nchord > 6 ? 5. / (nchord - 1) : 1.); if (art == DEAD) { both(0, STRIKE, -1, 0, vel, down ? 3 : 4); return; } (void)most;
        for (int i = 0; i < nchord; i++) { const int q = down ? i : nchord - 1 - i; if (!down && i >= std::max(3, nchord - 1) && nchord > 3) break; both(i * gap, PLUCK, strFor[q], tone_(q), vel * (down ? 1.f : .86f) * (art == MUTE ? .9f : 1.f), art); }
    }
    /* the held keys as a chord on the strings */
    double tone_(int i) const { return oneKey < 0 ? tuned(chord[i]) : chord[i] - oneKey + tuned(oneKey); }      /* a chord grown out of one key keeps its shape in any scale */
    void grip()
    {
        int c[NC], n = 0; for (int i = 0; i < 128 && n < NC; i++) if (key[i].in) c[n++] = i; if (n == 0) return; const int before = nchord, was = nchord ? chord[0] : -1; oneKey = -1; if (n == 1 && k.shape > 0) { oneKey = c[0]; const auto &q = SHAPES[k.shape]; const int root = c[0]; n = 0; for (int i = 0; i < q.n; i++) { int t = root + q.at[i]; while (t > TOP) t -= 12; bool in = false; for (int j = 0; j < n; j++) in |= c[j] == t; if (!in) c[n++] = t; } std::sort(c, c + n); }      /* above the last fret: an octave down */
        nchord = n; for (int i = 0; i < n; i++) chord[i] = c[i]; const int all = n; n = std::min(n, 6);
        /* rising notes on rising strings, as close to the hand as it goes */
        int best[6] = {}; double bs = 1e9; int pick[6]; auto go = [&](auto &&self, int i, int from, double cost) -> void { if (cost >= bs) return; if (i == n) { bs = cost; std::copy(pick, pick + n, best); return; } for (int s = from; s <= 6 - (n - i); s++) { const double f = tone_(i) - OPENS[s]; const double c1 = f < -.6 ? 400 - 20 * f : f > FRETS + .4 ? 400 + 20 * f : std::fabs(f - k.fret) + (f < .5 ? -1.5 : 0); pick[i] = s; self(self, i + 1, s + 1, cost + c1); } }; go(go, 0, 0, 0.);
        std::copy(best, best + n, strFor);
        for (int i = n; i < all; i++) { double cs = 1e9; strFor[i] = i; home[i] = 5; for (int s = 0; s < 6; s++) if (const double f = tone_(i) - OPENS[s]; f > -.6 && f < FRETS + .4 && std::fabs(f - k.fret) < cs) { cs = std::fabs(f - k.fret); home[i] = s; } }      /* more than six keys: the others sound along */
        for (int s = 0; s < NS; s++) { bool in = false; for (int i = 0; i < all; i++) if (strFor[i] == s) { in = true; pan(s, fan(i, all)); } if (!in && (g[0].now(s).on || g[1].now(s).on)) both(0, DAMP, s, 0, 1.2f); }
        if (before && was != chord[0]) both(0, FINGER, 0, 0, .7f);
    }
    void step(int i, float swingMs)
    {
        const auto &p = PATTERNS[patternFor(k.slot[k.slotNow])]; const char c = p.play[i], f = p.force[i]; const float push = 1 + .35f * bendForce, vel = std::min(1.f, std::max(.12f, (.30f + .078f * (float)(f == '.' ? 6 : f - '0')) * push)); const double late = swingMs + (i & 1 ? 1.5 : 0) * k.human + 3 * k.human * r.u();
        auto tone = [&](int q, int art) { if (!nchord) return; int o = 0; while (q >= nchord) { q -= nchord; o += 12; } int s = strFor[q]; double note = tone_(q) + o; if (o) { if (note > TOP) note -= 12; s = -1; for (int t = 5; t >= 0; t--) { const double fr = note - OPENS[t]; bool taken = false; for (int z = 0; z < nchord; z++) taken |= strFor[z] == t; if (fr >= -.5 && fr <= FRETS && !taken) { s = t; break; } } if (s < 0) s = std::min(5, strFor[nchord - 1]); if (note - OPENS[s] > FRETS || note < OPENS[s]) note = tone_(nchord - 1); } if (art == HARM && note < 62) note += 12; pan(s, fan(q, nchord)); both(late, PLUCK, s, note, vel, art); };
        if (c == '.') return; if (c == '|') { damp(late, .7f); return; }
        if (c >= '0' && c <= '5') tone(c - '0', OPEN); else if (c >= 'a' && c <= 'f') tone(c - 'a', MUTE); else if (c >= 'A' && c <= 'F') tone(c - 'A', HARM); else if (c == 'v' || c == '^') strum(c == 'v', OPEN, vel, 6); else if (c == 'm' || c == 'w') strum(c == 'm', MUTE, vel, 6); else if (c == 'x') strum(!(i & 1), DEAD, vel, 6);
        patArt = c >= 'a' && c <= 'f' ? MUTE : OPEN;
    }
    long long scratched = -100000; bool scratchDown = false;
    float bendForce = 0;      /* the pitch wheel, while the hand strums: how hard it hits */
    void hand()
    {
        if (!pattern()) { if (playing) { playing = false; lampStep = -1; damp(0, 1.2f); nchord = 0; for (auto &q : key) q.str = -1; } for (auto &q : key) q.in = q.down; wasHeld = holds(); wasRolling = rolling; return; }
        if ((wasHeld && !holds()) || (wasRolling && !rolling && k.hold)) { for (auto &q : key) q.in = q.down; chordNew = true; } wasHeld = holds(); wasRolling = rolling;      /* let go of, or the song stops: only what is really down plays on */
        int held = 0; for (auto &q : key) held += q.in; if (chordNew) { chordNew = false; if (held) { grip(); if (!playing) { playing = true; stepAt = -1; beat = 0; } idle = 0; } }
        if (!playing) return; if (!held) { if (foot || ring) idle = 0; else if (++idle > (long long)(SR / Q * 60 / bpm * .14)) { playing = false; lampStep = -1; damp(0, 1.2f); nchord = 0; return; } }
        const double sp = k.speed == 0 ? .5 : k.speed == 2 ? 2 : 1, per = 60 / bpm / 4 / sp; const double at = (rolling ? ppq * sp * 4 : beat * 4) + .0005; const int n = (int)std::floor(at); const int i = ((n % STEPS) + STEPS) % STEPS;
        if (n != stepAt) { const bool late = rolling && stepAt == -1 && at - n > .45; stepAt = n; lampStep = i; if (!late) step(i, i & 1 ? (float)(k.swing * .62 * per * 1000) : 0); } beat += Q / SR * bpm / 60 * sp;
    }
    void render(float *L, float *R)
    {
        for (int n = 0; n < 128; n++) if (const float t = semis ? semis[n] : 0.f; std::fabs(t - scaleWas[n]) > 1e-5f) { float now_[128]; for (int j = 0; j < 128; j++) now_[j] = semis ? semis[j] : 0.f; for (auto &q : g) q.rescale(scaleWas, now_); std::copy(now_, now_ + 128, scaleWas); break; }
        if (lingers) { lingers = 0; for (auto &q : key) if (q.until) { if (q.until > now) lingers = 1; else { q.until = 0; if (q.kept && !ring && !foot) { q.kept = false; if (!q.down && q.str >= 0 && stringFree(q.str)) both(0, DAMP, q.str, 0, 1.f); } } } }
        if (nf && --gather <= 0) begin(); hand(); apart(); lampSlot = k.slotNow;
        for (int s = 0; s < NS; s++) if (auto &t = trem[s]; t.on && (!key[t.note].down || key[t.note].str != s)) t.on = false;      /* nobody holds it any more */
        for (auto &t : trem) if (t.on) { while (t.next <= now + Q) { const float d = t.n & 1 ? .80f : .93f, sw = std::min(1.f, .66f + .012f * (float)t.n); const double ms = std::max(0., (double)(t.next - now) / 48); both(ms, PLUCK, t.str, tuned(t.note), t.vel * d * sw * (1 + .08f * r.b()), OPEN, 0, t.ch); t.n++; t.next += (long long)(SR * strokes() * (1 + .05 * k.human * r.b())); } }
        for (int j = 0; j < Q; j++) {
            for (int a = 0; a < na;) if (acts[a].t <= now) { const Act c = acts[a]; acts[a] = acts[--na]; auto &q = g[c.who]; switch (c.what) { case PLUCK: struck = now; q.home[c.str] = c.home; q.start(c.note, c.vel, c.art, c.str, false, c.from, c.ch); break; case HAMMER: q.home[c.str] = c.home; q.start(c.note, c.vel, c.art, c.str, true, c.from, c.ch); break; case GLIDE: q.slideTo(c.str, c.note, c.from); break; case SPLIT: q.home[c.str] = c.home; if (q.split(c.art, c.str)) q.slideTo(c.str, c.note, c.from); else q.start(c.note, c.vel, OPEN, c.str, false, 0, c.ch); break; case DAMP: q.damp(c.str, c.vel); break; case FINGER: q.finger(c.vel); break; case STRIKE: q.strike(c.art, c.vel, c.str < 0 ? -1 : c.home); break; default: q.hush(); } } else a++;
            /* one guitarist stands in the middle; two (DOUBLE) left and right; with SPREAD the notes of a chord are dealt out to both amps */
            dbl += ((k.twice ? 1.f : 0.f) - dbl) * .002f; wide += ((k.twice || k.spread ? 1.f : 0.f) - wide) * .002f; float a[2], b[2]; g[0].tick(a[0], a[1]); g[1].tick(b[0], b[1]); float x[2] = { a[0], a[1] + (b[1] - a[1]) * dbl };
            float kn = 0; if (thump > 1e-5f) { const float n = r.b() * thump; const float t = body[1].p(body[0].p(n)); x[0] += t * 1.6f; x[1] += t * 1.6f; kn = t * 1.6f; thump *= thK; }
            float y[2], lo_[2] = { 0, 0 }; if (share > 0 || shareTo > 0) { share += (shareTo - share) * .0006f; even += (evenTo - even) * .0008f; if (shareTo <= 0 && share < 1e-4f) share = 0; else alone(lo_, kn); }
            for (int i = 0; i < 2; i++) { if (i && wide < .001f) { y[i] = 0; continue; } float d = front[i].p(x[i]); if (share > 0) d += share * (lo_[i] * even - d); y[i] = amp[i].p(shade[i].p(d)); }
            const float both_ = std::min(dbl, wide), one = 1 - wide, fan_ = wide - both_, near = .93f * both_ + .70f * fan_, far = .10f * both_ + .04f * fan_; float l = y[0] * (near + .74f * one) + y[1] * far * wide, rr = y[1] * near * wide + y[0] * (far + .74f * one); sway.run(l, rr); behind.run(l, rr, k.delay, k.repeats, k.hall); L[j] = l; R[j] = rr; now++;
        }
        any = na > 0 || thump > 1e-5f || playing; for (auto &q : g) any |= q.sounds(); const float dead = g[0].shotLevel(); float most[6]; int by[6]; for (int s = 0; s < 6; s++) { most[s] = -1; by[s] = -1; } for (int s = 0; s < NS; s++) if (const auto &w = g[0].now(s); w.on && w.level > most[g[0].home[s]]) { most[g[0].home[s]] = w.level; by[g[0].home[s]] = s; }
        for (int s = 0; s < 6; s++) { shown[s].loud = std::max(std::max(0.f, most[s]), dead); if (by[s] < 0) shown[s].fret = -1.f; else { const auto &w = g[0].now(by[s]); shown[s].fret = std::min(FRETS + 1.f, std::max(0.f, (float)(w.note + g[0].off(w) + g[0].bendNow[w.ch] - OPENS[s]))); } }
    }
};
}
