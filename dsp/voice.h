/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
/* One guitarist: six strings, real pick strokes. An open note is the recording, and when that ends the string rings on in a loop of its own.
 * A palm mute is the recording's first period in a loop that loses energy to the hand on every pass. Everything runs at 48 kHz and takes no memory while it plays. */
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
namespace ml {
constexpr double SR = 48000, PI = 3.14159265358979323846;
constexpr int OPENS[6] = { 36, 41, 46, 51, 55, 60 }, FRETS = 22, TOP = OPENS[5] + FRETS, NS = 16;      /* C standard, 22 frets: six strings, and ten more of the same kind for chords no hand could grip */
enum Art { OPEN, MUTE, HARM, TREM, DEAD, NART };
enum Pick { NECK, NECK_MID, MIDDLE, MID_BRIDGE, BRIDGE };
inline double hz(double n) { return 440 * std::pow(2., (n - 69) / 12); }
inline double semi(double n) { return std::pow(2., n / 12); }
struct Rng { uint32_t s = 1; float u() { s = s * 1664525u + 1013904223u; return (float)(s >> 8) / 16777216.f; } float b() { return 2 * u() - 1; } };
struct LP1 { float z = 0, a = 1; void f(double h) { a = (float)(1 - std::exp(-2 * PI * h / SR)); } float p(float x) { z += a * (x - z); return z; } };
struct Biq { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float p(float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float)y; }
    void clear() { z1 = z2 = 0; }
    enum { LOW, HIGH, BELL, LOWSHELF, HIGHSHELF };
    void set(int t, double f, double q, double g = 0, double fs = SR)
    {
        const double A = std::pow(10, g / 40), w = 2 * PI * f / fs, c = std::cos(w), s = std::sin(w), al = s / (2 * q); double a0;
        if (t == LOW) { a0 = 1 + al; b0 = (1 - c) / 2; b1 = 1 - c; b2 = b0; a1 = -2 * c; a2 = 1 - al; }
        else if (t == HIGH) { a0 = 1 + al; b0 = (1 + c) / 2; b1 = -(1 + c); b2 = b0; a1 = -2 * c; a2 = 1 - al; }
        else if (t == BELL) { a0 = 1 + al / A; b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a1 = -2 * c; a2 = 1 - al / A; }
        else { const double r = 2 * std::sqrt(A) * al; const int k = t == LOWSHELF ? 1 : -1; a0 = (A + 1) + k * (A - 1) * c + r; b0 = A * ((A + 1) - k * (A - 1) * c + r); b1 = k * 2 * A * ((A - 1) - k * (A + 1) * c); b2 = A * ((A + 1) - k * (A - 1) * c - r); a1 = -k * 2 * ((A - 1) + k * (A + 1) * c); a2 = (A + 1) + k * (A - 1) * c - r; }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    } };
struct Line { static constexpr int N = 2048; float b[N]; int w; void clear() { std::memset(b, 0, sizeof b); w = 0; } void push(float x) { b[w] = x; w = (w + 1) & (N - 1); }
    float at(double d) const
    {
        const double p = w - 1 - d; const int i = (int)std::floor(p); const float f = (float)(p - i); const float a = b[(i - 1) & (N - 1)], c = b[i & (N - 1)], e = b[(i + 1) & (N - 1)], g = b[(i + 2) & (N - 1)];
        const float c1 = .5f * (e - a), c2 = a - 2.5f * c + 2 * e - .5f * g, c3 = .5f * (g - a) + 1.5f * (c - e); return ((c3 * f + c2) * f + c1) * f + c;
    } };
/* the recorded strokes, 16 bit */
struct Stroke { int note = 0, str = 0, soft = 0, rr = 0, at = 0, len = 0; float cent = 0, gain = 1; int kind = 0, arrive = 0, frets = 0; };      /* kind: 0 the bridge pickup, 1 the neck pickup, 2 palm mute; without a note: 3 dead strings down, 4 up, 5 the pick along a string; 6 a finger sliding up, 7 down: over how many frets, after how many samples it arrives */
struct Tank {
    std::vector<Stroke> t; std::vector<int16_t> pcm; std::atomic<bool> ready { false }; int total = 0;
    bool parse(const char *d, size_t n)      /* bank.bin (tools/sound/bank.py) */
    {
        if (n < 12 || std::memcmp(d, "MOL1", 4) != 0) return false;
        int c[2]; std::memcpy(c, d + 4, 8); if (c[0] < 1 || n < 12 + (size_t)c[0] * 40) return false; total = c[1]; t.resize((size_t)c[0]);
        for (int i = 0; i < c[0]; i++) { int q[8]; float f[2]; std::memcpy(q, d + 12 + i * 40, 32); std::memcpy(f, d + 12 + i * 40 + 32, 8); t[(size_t)i] = { q[0], q[1], q[2] & 1, q[3], q[4], q[5], f[0], f[1], q[2] >> 1, q[6], q[7] }; } return true;
    }
};

/* measured on the examples by ear and by picture: the pickup, and the hand on the bridge */
struct Tone { float shelfHz = 1012.74f, shelfDb = 14.6107f, coilHz = 4784.8f, coilDb = 2.32526f, coilQ = 1.20845f, combAt = .240962f, comb = .122327f; };
struct Hand { float low = 52.9299f, high = 417.933f, corner = 2.93876f, settle = 6.27206f, begin = .772393f, thud = .06f, skin = .0005f, periods = .601472f, second = .157172f, spread = .00474f, level = 3.96633f, drop = .02f, midHz = 843.529f, midDb = 3.90285f, pickDb = -5.87057f, lowDb = 7.80521f; };

/* a string as a loop: two planes, a loss that takes the overtones first */
struct Loop {
    Line in, lp[2]; Biq lf[2]; float ap[2], apx[2]; double P = 300, pd = 0, f0 = 100; float aL = 0, aH = 0, gL = 1, gH = 1, mix = .3f, spread = 0, det = 0; int n = 0;
    void open(double note, float lowDb, float highDb, float corner, float second, float spr, float detune)
    {
        in.clear(); for (int k = 0; k < 2; k++) { lp[k].clear(); lf[k].clear(); ap[k] = apx[k] = 0; } n = 0; f0 = hz(note); P = SR / f0; aL = lowDb; aH = highDb; mix = second; spread = spr; det = detune; for (auto &q : lf) q.set(Biq::LOW, std::min(corner * f0, 9000.), .7071); gains(1);
    }
    void gains(double m)
    {
        gL = (float)std::pow(10., -aL * m * P / SR / 20); gH = (float)std::pow(10., -aH * m * P / SR / 20);
        const double w = 2 * PI * f0 / SR, cw = std::cos(w), sw = std::sin(w), c2 = std::cos(2 * w), s2 = std::sin(2 * w); const auto &q = lf[0]; const double nr = q.b0 + q.b1 * cw + q.b2 * c2, ni = -q.b1 * sw - q.b2 * s2, dr = 1 + q.a1 * cw + q.a2 * c2, di = -q.a1 * sw - q.a2 * s2, d = dr * dr + di * di, hr = (nr * dr + ni * di) / d, hi = (ni * dr - nr * di) / d;
        const double re = gH + (gL - gH) * hr, im = (gL - gH) * hi, ph = -std::atan2(im, re), pa = -(std::atan2(-sw, spread + cw) - std::atan2(-spread * sw, 1 + spread * cw)); pd = (ph + pa) / w;      /* keeps the fundamental in tune */
    }
    float run(float e, double Pe)
    {
        float o = 0; for (int k = 0; k < 2; k++) { const float y = lp[k].at(Pe * (1 + (k ? det : -det * .3)) - pd - 1); float z = gH * y + (gL - gH) * lf[k].p(y); if (k) z *= .9985f; const float a = spread * z + apx[k] - spread * ap[k]; apx[k] = z; ap[k] = a; const float v = e + a; lp[k].push(v); o += v * (k ? mix : 1 - mix); }
        return o;
    }
};
struct Eq { int type; double hz, q, db; };
constexpr Eq NECKEQ[2] = { { Biq::LOWSHELF, 260, .7, 6.5 }, { Biq::BELL, 1080, .8, -3 } };      /* slides, palm mutes and dead strings were recorded with the bridge pickup: what makes them the neck pickup (measured on the strokes of both) */
constexpr float MIDDB = -3.f, MIDG = .84f;      /* the middle pickup, computed from the bridge's */
inline int source(int pick) { return pick <= NECK_MID ? 1 : 0; }      /* neck and bridge are recorded; what lies between is made of the nearer one */
struct Voice {
    const Stroke *s = nullptr; double pos = 0, rate = 1, note = 0, from = 0; int slideN = 0, slideT = 0, art = OPEN, age = 0, hn = 1, ch = 1; bool on = false, palm = false, mute = false; int stay = 0; float vel = .8f, g = 0, fade = 1, fadeK = 0, env = 1, envK = 1, kL = 1, kM = 1, kH = 1, eL = 1, eM = 1, eH = 1, softMix = 0, drop = 0, fin = 0, finK = 0, level = 0;
    LP1 l1, l2, soft, sq, b1; Biq fb, tb, sk, eq[3]; Line node, brd; Loop loop; double winA = 0, winB = 0; float th = 0, thK = 0, re = 0, reTo = 0; int ringAt = 0; double ringP = 0; float settle = 0, begin = 1; bool dead = false; int rk = 0; float sh = 0; float pan = 0, gl = 1, gr = 1, top = 0, swell = 1, swellTo = 1, dull = 0; LP1 dl; int fret = 0, fretAge = 1 << 20; bool real = false; Biq far[2], thin; int pick = BRIDGE;
};
/* a whole stroke as it was recorded: the pick over dead strings, or along one of them */
struct Shot { const Stroke *s = nullptr; double pos = 0, rate = 1; bool on = false, one = false; float g = 0, fade = 1, fadeK = 0, mix = 0, level = 0; LP1 soft; Biq lo, hi; };
/* a finger that rocks on a string, as it was measured on 25 recorded notes: the note stands first; then the finger pulls it up and lets it back, a hair below the note.
   No two swings are alike: each has its own height and its own time; the first are the highest and a little slower. 1 is as far as it goes at most */
struct Rock {
    static constexpr int STEP = 16; int age = 1 << 28, wait = 0, n = 0, len = 1, swing = 0; float a = 0, b = 0, at = 0, own = 1; bool going = false, up = false;
    void still(int w) { wait = w; n = 0; len = 1; swing = 0; a = b = at = 0; going = up = false; }
    void next(Rng &r)
    {
        up = !up; a = b; n = 0; const float hz = (4.0f + .7f * (1 - std::exp(-.5f * swing))) * own * (1 + .13f * r.b());
        if (up) { b = (.70f + .28f * std::exp(-.35f * std::max(0, swing - 2))) * (1 + .30f * r.b()); swing++; } else b = -.20f * (1 + .35f * r.b());
        len = std::max(STEP, (int)(SR * (up ? .54f : .46f) / hz));
    }
    void tick(Rng &r, bool wanted)
    {
        if (age < 1 << 28) age += STEP; if (!going) { if (wait > 0) wait -= STEP; else if (wanted) { going = true; next(r); } return; }
        n += STEP; while (n >= len) { const int over = n - len; next(r); n = over; } at = a + (b - a) * (.5f - .5f * (float)std::cos(PI * n / len));
    }
};
struct Shown { std::atomic<float> loud { 0 }, fret { -1 }; };

struct Guitarist {
    Tank *tank = nullptr; Voice v[NS][2]; int cur[NS] = {}, last[NS] = {}, home[NS] = { 0, 1, 2, 3, 4, 5 }; float panTo[NS] = {}; struct Later { int wait = 0; double note = 0, seconds = 0; } later[NS];      /* home: which of the six it sounds like; panTo: -1 left, 1 right */
    Rng r; Tone tone; Hand hand; Biq coil[6][2]; Rng rr; Rock rocks[2 * NS + 1]; float vd = 0, vdTo = 0, vk[NS] = {}; int vn = 0;      /* the fingers that rock: how far they go at most (semitones); each string a hair more or less */
    Rock press[17]; float pd[17] = {}, pdTo[17] = {};      /* MPE: every key rocks its own string, the harder it is pressed the further (by channel) */
    float bend[17] = {}, bendNow[17] = {}; int pickup = BRIDGE; float decay = .5f, noise = .5f, squeak = 0, sqK = .999f; Biq sqF; Shot shot[4]; int shotNow = 0, shotLast[2] = { -1, -1 }, shotPick = -1; Biq place[2];
    void prepare(Tank *t, uint32_t seed) { tank = t; r.s = seed; for (auto &a : v) for (auto &w : a) w.on = false; for (auto &w : shot) w.on = false; shotPick = -1; for (auto &c : coil) { c[0].set(Biq::LOWSHELF, tone.shelfHz, .6, tone.shelfDb); c[0].clear(); c[1].set(Biq::BELL, tone.coilHz, tone.coilQ, tone.coilDb); c[1].clear(); } vd = vdTo = 0; vn = 0; rr.s = seed * 31u + 7u; for (auto &q : rocks) q = Rock(); for (auto &q : press) q = Rock(); std::fill(pd, pd + 17, 0.f); std::fill(pdTo, pdTo + 17, 0.f); for (int i = 0; i < NS; i++) vk[i] = 1 + .07f * std::sin(i * 2.4f + (float)(seed % 7)); std::fill(bend, bend + 17, 0.f); std::fill(bendNow, bendNow + 17, 0.f); std::fill(panTo, panTo + NS, 0.f); for (auto &l : later) l.wait = 0; squeak = 0; }
    Voice &now(int s) { return v[s][cur[s]]; }
    bool sounds() const { for (auto &w : shot) if (w.on) return true; for (auto &a : v) for (auto &w : a) if (w.on) return true; return false; }
    const Stroke *choose(double note, int str, bool soft, int kind)
    {
        const Stroke *b = nullptr; float bs = 1e9f; for (auto &q : tank->t) { if (q.kind != kind) continue; float d = (float)std::abs(q.note - note); if (q.note < note) d += .4f; d += (float)std::abs(q.str - home[str]) * 2.2f; d += q.soft != (int)soft ? 3.f : 0; d += q.at == last[str] ? 2.6f : 0; d += r.u() * .9f; if (d < bs) { bs = d; b = &q; } } if (b) last[str] = b->at; return b;
    }
    /* how quickly it dies away in the recording, dB a second: the string goes on just so when the recording is over. (Of a slide there is too little to tell: as strings do at this pitch) */
    float dying(const Voice &w) const
    {
        const float like = 2.4f + .17f * (float)std::max(0., w.note - OPENS[0]); const Stroke &q = *w.s; if (q.kind > 1 || q.len < 48000) return like; auto loud = [&](double a) { double e = 1; const int i = q.at + (int)(q.len * a); for (int j = 0; j < 4800; j += 3) { const double x = tank->pcm[(size_t)(i + j)]; e += x * x; } return 10 * std::log10(e); };
        return std::min(1.3f * like, std::max(.6f * like, (float)((loud(.36) - loud(.74)) / (.38 * q.len / SR) * w.rate)));
    }
    /* a string is struck (hammer: the finger alone makes it sound; slideFrom: the finger comes from another fret) */
    void start(double note, float vel, int art, int str, bool hammer, double slideFrom, int ch = 1)
    {
        v[str][cur[str] ^ 1].pick = pickup;
        Voice &o = now(str); if (o.on && o.fadeK == 0) o.fadeK = (float)(1 / ((hammer ? .009 : .0035) * SR)); cur[str] ^= 1; Voice &w = now(str);
        w.on = false; w.sh = 0; land(w); w.re = w.reTo = 0; w.art = art; w.note = note; w.vel = vel; w.ch = ch; w.hn = 1; w.age = 0; w.slideN = w.slideT = 0; w.from = 0; w.fade = 1; w.fadeK = 0; w.kL = w.kM = w.kH = w.eL = w.eM = w.eH = 1; w.drop = 0; w.fin = 0; w.l1.z = w.l2.z = w.soft.z = w.sq.z = 0; w.palm = false; w.mute = art == MUTE || art == DEAD; w.dead = art == DEAD; w.level = 0; w.top = 0; w.swell = w.swellTo = 1; w.real = false; w.loop.n = 0; later[str].wait = 0; w.dull = 0; w.fret = 0; w.fretAge = 1 << 20; w.dl.f(2300); w.pan = panTo[str]; side(w);
        double src = note; if (art == HARM) { w.hn = note >= 76 ? 4 : note >= 69 ? 3 : 2; src = note - (w.hn == 2 ? 12 : w.hn == 3 ? 19.02 : 24); while (src < 38) { src += 12; w.hn = std::max(1, w.hn / 2); } }
        w.s = choose(src, str, vel < .62f || hammer, w.mute ? 2 : source(pickup)); if (w.s == nullptr) return;
        w.rate = semi(src - w.s->note - w.s->cent / 100. + r.b() * .018); w.pos = w.s->at + (hammer ? SR * (.016 + .006 * r.u()) : 70 + r.u() * 26);
        w.g = w.s->gain * std::pow(vel, 1.25f) * (hammer ? .72f : 1.f) * (art == HARM ? 1.35f : w.palm ? 1.7f : 1.f) * (1 + .05f * r.b());
        w.thin.set(Biq::LOWSHELF, 230, .6, MIDDB); w.thin.clear();
        if (w.mute && source(pickup)) for (int i = 0; i < 2; i++) { w.far[i].set(NECKEQ[i].type, NECKEQ[i].hz, NECKEQ[i].q, NECKEQ[i].db); w.far[i].clear(); }
        w.l1.f(320); w.l2.f(1600); w.b1.f(900); w.b1.z = 0; w.soft.f(700 + 7000 * vel); w.softMix = hammer ? .75f : std::max(0.f, (.8f - vel) * 1.1f); if (art == HARM) { w.softMix = .55f; w.soft.f(2300); } w.sq.f(2600);
        w.env = hammer ? 0.f : 1.f; w.envK = hammer ? (float)(1 / (.007 * SR)) : 1.f; w.brd.clear(); w.node.clear(); w.ringAt = w.dead ? 1 << 30 : w.s->at + (int)(w.s->len * (w.mute ? .50 : art == HARM ? .10 + .02 * r.u() : .80 + .05 * r.u()));
        if (w.dead) { auto per = [](double d) { return (float)std::pow(10., -d / 20 / SR); }; const double q = 1.25 - .5 * decay; w.kL = per(520 * q); w.kM = per(640 * q); w.kH = per(420 * q); }
        else if (w.mute) { const double k = decay - .5, u = k < 0 ? -2 * k : 0, o = k > 0 ? 2 * k : 0; auto per = [](double d) { return (float)std::pow(10., -d / 20 / SR); }; w.kL = per(84 * u * u + 20 * u - 13 * o); w.kM = per(120 * u * u + 30 * u - 20 * o); w.kH = per(170 * u * u + 40 * u - 26 * o); w.stay = o > 0 ? (int)(SR * .9) : 0; }      /* recorded so: the hand presses harder, or lies more loosely (what decays too quickly is held up for a moment) */ w.ringP = SR / hz(note);
        if (w.palm) {
            const double k = (1.75 - 1.5 * decay) * (1 + .10 * r.b()); w.loop.open(note, (float)((w.dead ? 620 : hand.low) * k), (float)((w.dead ? 1100 : hand.high) * k * std::pow(2., (note - 55) / 70.)), hand.corner, hand.second * (1 + .3f * r.b()), hand.spread, .00055f * (1 + r.u())); w.loop.gains(hand.begin);
            w.winA = 90 + hand.periods * w.loop.P; w.winB = w.winA + .9 * w.loop.P; w.tb.set(Biq::LOW, 115 + 35 * r.u(), 1.2); w.tb.clear(); w.sk.set(Biq::LOW, 1500 + 500 * r.u(), .7); w.sk.clear(); w.th = (w.dead ? 3.f : 1.f) * hand.thud * (.5f + .6f * vel) * (1 + .3f * r.b()); w.thK = (float)std::exp(-1 / (.016 * SR));
            w.eq[0].set(Biq::BELL, hand.midHz, .7, hand.midDb); w.eq[1].set(Biq::BELL, 2800, .8, hand.pickDb); w.eq[2].set(Biq::LOWSHELF, 230, .7, hand.lowDb); for (auto &q : w.eq) q.clear(); w.drop = hand.drop * (.5f + .6f * vel);
        }
        if (slideFrom > 0 && std::abs(slideFrom - note) > .5) { w.from = slideFrom - note; w.slideT = (int)(SR * (.05 + .021 * std::abs(w.from))); }
        w.on = true;
    }
    /* the finger goes to another fret of the string that sounds; seconds: how long it takes (0: as far as it is) */
    static double slideTime(double far) { static const double t[8] = { .026, .026, .115, .155, .190, .212, .230, .245 }; const double n = std::fabs(far), m = std::min(n, 6.999); const int i = (int)m; return t[i] + (t[i + 1] - t[i]) * (m - i) + .014 * std::max(0., n - 7); }      /* measured on real slides */
    bool slideTo(int str, double note, double seconds = 0)
    {
        if (Voice &w = now(str); !w.on || w.fadeK > 0) return false; later[str].wait = 0; const double far = note - now(str).note; if (seconds <= 0) seconds = slideTime(far);
        const int n = (int)std::lround(std::fabs(far)); int real = 7; while (real > 1 && .026 + .0155 * (real - 1) > (n > real ? .6 : 1.25) * seconds) real--;      /* the recordings go over seven frets, and a finger needs its time: what is further or quicker is stepped to first */
        if (n > real && !now(str).mute) { const double t = std::max(.006, seconds - std::max(.4 * seconds, .026 + .0155 * (real - 1))); later[str] = { std::max(1, (int)(t * SR)), note, std::max(.026, seconds - t) }; return step(str, note - std::copysign((double)real, far), t); }
        return slide(str, note, seconds) || step(str, note, seconds);
    }
    /* a finger slides out of a note that goes on ringing: the note sounds on another string as well, and there it slides away */
    bool split(int from, int to)
    {
        if (from == to) return false; const Voice &o = now(from); if (!o.on || o.fadeK > 0 || o.s == nullptr) return false; if (Voice &w = now(to); w.on && w.fadeK == 0) w.fadeK = (float)(1 / (.0035 * SR)); cur[to] ^= 1; Voice &w = now(to); w = o; w.env = 0; w.envK = (float)(1 / (.010 * SR)); w.fin = 0; w.sh = 0; w.pan = panTo[to]; side(w); later[to].wait = 0; return true;
    }
    /* another recording takes over in the middle of the note, as loud as it and in step with it. from: where in it (samples), at: the pitch that sounds, lead: how much later it may begin */
    Voice &takeOver(int str, const Stroke *b, double from, double at, double note, double fade)
    {
        Voice &o = now(str); const double ro = o.real ? o.rate : semi(at - o.s->note - o.s->cent / 100.), rn = o.real || b->kind > 5 ? semi(note - b->note - b->cent / 100.) : semi(at - b->note - b->cent / 100.), P = SR / hz(at); auto s16 = [&](double q) { return (float)tank->pcm[(size_t)q]; };
        const bool inside = o.loop.n == 0 && o.pos + 1600 * ro + 8 < o.s->at + o.s->len; float lo = 1e-3f, ln = 1e-3f; double best = -1e30, p = from; int lag = 0; const int N = b->kind > 5 ? 64 : 128, hop = b->kind > 5 ? 5 : 6;      /* (a slide begins with only a few waves of the old note) */
        if (inside) for (int k = 0; k < 40; k++) { double c = 0, e = 1; for (int i = 0; i < N; i++) { const double x = s16(p + (k * P / 40 + i * hop) * rn); c += s16(o.pos + i * hop * ro) * x; e += x * x; } c /= std::sqrt(e); if (c > best) { best = c; lag = k; } }
        p += lag * P / 40 * rn; const int M = b->kind > 5 ? 128 : 256; for (int i = 0; i < M; i++) { ln += std::fabs(s16(p + i * 6 * rn)); if (inside) lo += std::fabs(s16(o.pos + i * 6 * ro)); } const float ratio = inside ? lo / ln : o.level / std::max(1e-6f, o.g * o.swell * ln / ((float)M * 32768.f));
        cur[str] ^= 1; Voice &w = now(str); w = o; w.s = b; w.pos = p; w.g = o.g * o.swell * std::min(8.f, std::max(.04f, ratio)); w.swellTo = o.swellTo / o.swell; w.swell = 1; w.loop.n = 0; w.ringAt = o.dead ? 1 << 30 : b->at + (int)(b->len * (.80 + .05 * r.u())); w.env = 0; w.envK = (float)(1 / (fade * SR)); w.fin = 0; o.fadeK = (float)(1 / (2.2 * fade * SR)); return w;
    }
    void keepUp(Voice &w) { if (w.top > 0) w.swellTo = w.level < .5f * w.top ? std::min(30.f, w.swell * .5f * w.top / std::max(1e-6f, w.level)) : w.level > w.top ? w.swell * w.top / w.level : w.swellTo; }      /* a string that is only slid along dies away; it stays loud enough to go on with */
    /* the slide as a finger did it: one that goes over as many frets, ends near this note and takes about as long as there is time */
    bool slide(int str, double note, double seconds)
    {
        Voice &o = now(str); const double far = note - o.note; const int n = (int)std::lround(std::fabs(far)), kind = far > 0 ? 6 : 7; if (n < 1 || n > 7 || o.mute || o.hn > 1 || v[str][cur[str] ^ 1].on) return false; keepUp(o);
        const Stroke *b = nullptr; double bs = 1e9; for (auto &q : tank->t) if (q.kind == kind && q.frets == n) { const double t = q.arrive / SR / semi(note - q.note), c = std::fabs(note - q.note) + 1.0 * std::abs(q.str - home[str]) + 5 * std::fabs(std::log2(t / seconds)) + (q.at + q.len == last[str] ? 2.5 : 0) + .9 * r.u(); if (c < bs) { bs = c; b = &q; } } if (b == nullptr) return false; last[str] = b->at + b->len;
        const double was = o.note; Voice &w = takeOver(str, b, b->at, was, note, .0055); w.real = true; land(w); w.re = w.reTo = 0; w.note = note; w.ringP = SR / hz(note); w.rate = semi(note - b->note - b->cent / 100.); w.from = was - note; w.slideN = 0; w.slideT = std::max(1, (int)((b->at + b->arrive - w.pos) / w.rate)); w.dull = 0; w.fret = 0; w.fretAge = 1 << 20;
        if (source(w.pick)) { w.far[0].set(NECKEQ[0].type, NECKEQ[0].hz, NECKEQ[0].q, NECKEQ[0].db); w.far[1].set(NECKEQ[1].type, NECKEQ[1].hz, NECKEQ[1].q, NECKEQ[1].db); if (!o.real) for (auto &q : w.far) q.clear(); } return true;
    }
    /* and without a recording (palm mutes): from fret to fret */
    bool step(int str, double note, double seconds)
    {
        if (Voice &w = now(str); !w.palm && w.s != nullptr && w.hn == 1 && std::fabs(note - w.s->note) > 4.5) regrip(str, note);
        Voice &w = now(str); const double o = w.real ? 0 : off(w), was = w.note; land(w); w.real = false; w.from = was - note + o + w.re; w.re = w.reTo = 0; w.rate *= semi(note - was); w.note = note; w.ringP = SR / hz(note); if (w.palm || w.loop.n > 0) { w.loop.P *= semi(was - note); w.loop.f0 = hz(note); w.loop.gains(1); }
        keepUp(w); w.slideN = 0; w.slideT = std::max(1, (int)(SR * seconds)); return true;
    }
    /* far from where it was recorded a string would sound like a toy */
    void regrip(int str, double note)
    {
        Voice &o = now(str); if (v[str][cur[str] ^ 1].on) return; const double at = o.note + (o.real ? 0 : off(o)) + o.re; const Stroke *b = choose(note, str, true, o.mute ? 2 : source(o.pick)); if (b == nullptr || b == o.s || std::fabs(b->note - note) > std::fabs(o.s->note - note) - 2) return;
        const double rn = semi(at - b->note - b->cent / 100.); const double p = b->at + std::min(std::max((double)o.age, SR * .09), b->len * (o.mute ? .20 : .30)); if (p + SR / hz(at) * rn + 1600 * rn + 8 > b->at + b->len) return;
        const double was = o.note; Voice &w = takeOver(str, b, p, at, was, .010); w.rate = semi(was - b->note - b->cent / 100.); w.real = false;
    }
    /* the pick over strings that are held but not pressed down (str < 0: all six, and whatever sounded is still), or its edge along a wound one */
    void strike(int kind, float vel, int str)
    {
        const Stroke *b = nullptr; int n = 0; for (int go = 0; go < 2 && b == nullptr; go++) for (auto &q : tank->t) if (q.kind == kind && (go || (q.at != shotLast[0] && q.at != shotLast[1])) && r.u() * (float)++n < 1) b = &q; if (b == nullptr) return; shotLast[1] = shotLast[0]; shotLast[0] = b->at;
        if (str < 0) { for (auto &a : v) for (auto &w : a) if (w.on && w.fadeK == 0) w.fadeK = (float)(1 / (.006 * SR)); for (auto &w : shot) if (w.on && w.fadeK == 0) w.fadeK = (float)(1 / (.008 * SR)); }
        if (shotPick != pickup) { shotPick = pickup; static const float at[5][4] = { { 260, 6.5f, 1700, -3 }, { 900, -3, 1700, -2 }, { 400, 3, 1700, -1.5f }, { 700, -3, 1900, 0 }, { 420, 0, 1900, 0 } }; const auto &q = at[pickup]; place[0].set(pickup == NECK_MID || pickup == MID_BRIDGE ? Biq::BELL : Biq::LOWSHELF, q[0], .7, q[1]); place[1].set(Biq::HIGHSHELF, q[2], .7, q[3]); if (pickup == NECK) for (int i = 0; i < 2; i++) place[i].set(NECKEQ[i].type, NECKEQ[i].hz, NECKEQ[i].q, NECKEQ[i].db); }
        Shot &w = shot[shotNow = (shotNow + 1) & 3]; w.s = b; w.pos = b->at + 1; w.rate = semi(.35 * r.b()); w.one = str >= 0; w.g = b->gain * std::pow(vel, 1.15f) * (1 + .06f * r.b()) * (w.one ? .55f : 1.f); w.fade = 1; w.fadeK = 0; w.level = 0; w.mix = std::max(0.f, (.85f - vel) * 1.15f); w.soft.f(900 + 6500 * vel); w.soft.z = 0;
        if (w.one) { const double f = hz(OPENS[str] + 5); w.lo.set(Biq::HIGH, f * .8, .8); w.hi.set(Biq::LOW, std::min(6500., f * 11), .7); w.lo.clear(); w.hi.clear(); } w.on = true;
    }
    float struckDead()
    {
        float sum = 0; bool any = false; for (auto &w : shot) {
            if (!w.on) continue; any = true; const int i = (int)w.pos; if (i + 3 >= w.s->at + w.s->len) { w.on = false; continue; }
            const float f = (float)(w.pos - i); const int16_t *p = &tank->pcm[(size_t)i]; const float a = p[-1], b = p[0], c = p[1], d = p[2], c1 = .5f * (c - a), c2 = a - 2.5f * b + 2 * c - .5f * d, c3 = .5f * (d - a) + 1.5f * (b - c); float y = (((c3 * f + c2) * f + c1) * f + b) * (1 / 32768.f); w.pos += w.rate;
            y += std::min(1.f, w.mix) * (w.soft.p(y) - y); if (w.one) y = w.hi.p(w.lo.p(y)); if (w.fadeK > 0) { w.fade -= w.fadeK; if (w.fade <= 0) { w.on = false; continue; } } y *= w.g * w.fade * w.fade; w.level += (std::fabs(y) - w.level) * .0012f; sum += y;
        }
        return any && shotPick != BRIDGE ? place[1].p(place[0].p(sum)) : sum;
    }
    float shotLevel() const { float l = 0; for (auto &w : shot) if (w.on && !w.one) l = std::max(l, w.level); return l; }
    /* a finger that slides on frets, not a steel bar: the pitch waits, then steps from fret to fret, and it is there with the last one. fret: how many it has passed */
    double off(const Voice &w, int *fret = nullptr) const
    {
        if (w.slideT <= 0 || w.slideN >= w.slideT) return 0; const int n = std::max(1, (int)std::lround(std::fabs(w.from))); const double per = (double)w.slideT / n, t = w.slideN / per + .65; const int i = std::min(n, (int)t); if (fret) *fret = i; if (i == 0) return w.from;
        const double e = (t - i) * per / SR, k = std::min(1., e / std::min(.0032, .5 * per / SR)); return w.from * (1 - (i - 1 + k * k * (3 - 2 * k)) / n);
    }
    /* the finger or the hand stops the string: the bright part first */
    void damp(int str, double scale)
    {
        Voice &w = now(str); if (!w.on) return; auto c = [&](double t) { return (float)std::exp(-1 / (t * scale * SR)); }; w.kL = std::min(w.kL, c(.034)); w.kM = std::min(w.kM, c(.020)); w.kH = std::min(w.kH, c(.010)); if (w.fin <= 0 && !w.palm) { w.fb.set(Biq::LOW, 420, .9); w.fb.clear(); w.fin = .055f * w.g * (.4f + noise) * (1 + .4f * r.b()); w.finK = (float)std::exp(-1 / (.012 * SR)); }
    }
    /* the scale changes under a sounding string: it goes along (each key: how far it was off, how far it is now) */
    void rescale(const float *was, const float *is) { for (auto &a : v) for (auto &w : a) if (w.on) { int k = 0; double best = 1e9; for (int n = 0; n < 128; n++) if (const double d = std::fabs(n + (double)was[n] - w.note - w.reTo); d < best) { best = d; k = n; } w.reTo += is[k] - was[k]; } }
    void hush() { for (auto &a : v) for (auto &w : a) if (w.on && w.fadeK == 0) w.fadeK = (float)(1 / (.012 * SR)); }
    void finger(float a) { squeak = std::max(squeak, a * noise * .010f); sqK = (float)std::exp(-1 / ((.03 + .03 * r.u()) * SR)); sqF.set(Biq::BELL, 1900 + 900 * r.u(), 3.0, 18); }
    static void side(Voice &w) { const float a = (w.pan + 1) * .785398f; w.gl = 1.414214f * std::cos(a); w.gr = 1.414214f * std::sin(a); }
    /* a finger has landed on a note: it stands for a while before it rocks, unless the wheel comes up later, then it follows the wheel; notes struck together are one hand and rock together */
    void land(Voice &w)
    {
        const int wait = vdTo > .01f ? (int)(SR * (.35 + .60 * rr.u())) : (int)(SR * .10); for (int i = 0; i <= 2 * NS; i++) if (auto &q = rocks[i]; q.age < (int)(.09 * SR) && !q.going) { w.rk = i; q.age = 0; return; }
        for (int i = 0; i <= 2 * NS; i++) { bool used = false; for (auto &a : v) for (auto &o : a) used |= &o != &w && o.on && o.rk == i; if (used) continue; auto &q = rocks[i]; q.still(wait); q.age = 0; q.own = 1 + .07f * rr.b(); w.rk = i; return; }
    }
    double shake(int s, Voice &w) { const float to = vk[s] * (pd[w.ch] > vd ? pd[w.ch] * press[w.ch].at : vd * rocks[w.rk].at); w.sh += (to - w.sh) * .004f; return w.sh; }
    void rock()
    {
        if (--vn > 0) return; vn = Rock::STEP;
        for (int c = 2; c < 17; c++) { pd[c] += (pdTo[c] - pd[c]) * .0048f; if (pd[c] < 1e-4f && pdTo[c] <= 0 && pd[c] > 0) { pd[c] = 0; press[c].still(0); } press[c].tick(rr, pdTo[c] > .005f); }
        if (vd < 1e-4f && vdTo <= 0) { if (vd > 0) { vd = 0; for (auto &q : rocks) q.still(0); } for (auto &q : rocks) q.tick(rr, false); return; }
        vd += (vdTo - vd) * .0048f; for (auto &q : rocks) q.tick(rr, vdTo > .01f);
    }
    void string(int s, float &L, float &R)
    {
        const double T0 = 1 / hz(OPENS[home[s]]);
        for (auto &w : v[s]) {
            if (!w.on) continue;
            const double o = w.real ? 0 : off(w), sw = (bendNow[w.ch] + shake(s, w) + o + w.drop + w.re); w.re += (w.reTo - w.re) * .002f; w.drop *= .99955f; const double ben = semi(sw);
            float y = 0; const int end = w.s->at + w.s->len; w.pos += w.rate * ben;
            if (const int i = (int)w.pos; i + 3 < end) { const float f = (float)(w.pos - i); const int16_t *p = &tank->pcm[(size_t)i]; const float a = p[-1], b = p[0], c = p[1], d = p[2]; const float c1 = .5f * (c - a), c2 = a - 2.5f * b + 2 * c - .5f * d, c3 = .5f * (d - a) + 1.5f * (b - c); y = (((c3 * f + c2) * f + c1) * f + b) * (1 / 32768.f); }
            if (w.palm) {
                auto &l = w.loop; if ((l.n & 31) == 0) { const double t = l.n / SR * 1000 - 2, q = t <= 0 ? 0 : 1 - std::exp(-t / hand.settle); l.gains(hand.begin + (1.25 - hand.begin) * q); }
                const double Pe = l.P / ben; float e = y - .995f * l.in.at(Pe); l.in.push(y); if (l.n > w.winA) e *= l.n >= w.winB ? 0.f : (float)(.5 + .5 * std::cos(PI * (l.n - w.winA) / (w.winB - w.winA))); y = l.run(e, Pe); const float up = std::min(1.f, l.n / 200.f), nz = r.b(); l.n++;
                y += w.tb.p(nz * 2.f) * w.th * up + w.sk.p(nz) * hand.skin * (w.th / hand.thud) * up; w.th *= w.thK; for (auto &q : w.eq) y = q.p(y); y *= hand.level;
            } else if (w.pos >= w.ringAt) {      /* the recording ends: one period of it goes on in the loop, over eight periods */
                auto &l = w.loop; if (w.loop.n == 0 || w.loop.n < 0) { const float a = w.mute ? 26.f : .6f * (w.hn > 1 ? 4.f + .06f * (float)std::max(0., w.note - 52) : std::min(7.f, dying(w)));      /* (a harmonic is one overtone alone: in the recording it beats and may vanish) */ w.loop.open(w.note, a, w.mute ? 70.f : a + 5.f, 5, .2f, 0, .0002f); w.loop.n = 1; }
                const double Pe = l.P / ben, q = (l.n - 1) / (8 * l.P); const float in = q < 1 ? (float)(.25 * (.5 - .5 * std::cos(2 * PI * q))) : 0.f, dry = q < 1 ? (float)(1 - (q - std::sin(2 * PI * q) / (2 * PI))) : 0.f; const float z = l.run(y * in, Pe); y = y * dry + z; l.n++;
            }
            if (w.hn > 1) { w.node.push(y); const double P = SR / hz(w.note + sw); float a = 0; for (int k = 0; k < w.hn; k++) a += w.node.at(1 + k * P); const float dry = y; y = a / (float)w.hn + dry * .35f * std::exp(-(float)w.age / (float)(.006 * SR)); }      /* a finger on the node: only every n-th overtone stays */
            if ((w.real || w.mute) && source(w.pick)) y = w.far[1].p(w.far[0].p(y));
            w.brd.push(y); auto two = [&](double d) { return y + .74f * w.brd.at(1 + d * T0 * SR); };      /* two pickups hear the same string a little apart */
            switch (w.pick) { case NECK_MID: y = .70f * two(.0475); break; case MID_BRIDGE: y = .70f * two(.0457); y = 1.32f * y - .40f * w.b1.p(y); break; case MIDDLE: y = MIDG * w.thin.p(y + .90f * w.brd.at(1 + .063 * T0 * SR) + .36f * w.brd.at(1 + .126 * T0 * SR)); break;      /* two and a half times as far from the bridge: what the bridge pickup hears, heard again a little later, twice */ default: break; }
            if (w.softMix > 0) y += std::min(1.f, w.softMix) * (w.soft.p(y) - y);
            const float lo = w.l1.p(y), mid = w.l2.p(y) - lo, hi = y - lo - mid; w.eL *= w.kL; w.eM *= w.kM; w.eH *= w.kH; y = lo * w.eL + mid * w.eM + hi * w.eH; if (w.stay > 0 && --w.stay == 0) w.kL = w.kM = w.kH = std::min(1.f, w.kL);
            if (w.env < 1) { w.env = std::min(1.f, w.env + w.envK); y *= w.env; }
            if (w.slideT > 0 && w.slideN < w.slideT) {      /* every fret: the string is let go and caught again, the winding rubs */
                if (w.real) w.slideN++; else { int i = 0; off(w, &i); if (i != w.fret) { w.fret = i; if (i > 0 && w.fretAge > 700) w.fretAge = 0; } w.slideN++; w.dull = std::min(1.f, w.dull + .004f); }
            } else { w.fret = 0; if (w.dull > 0) w.dull = std::max(0.f, w.dull - .0003f); }
            if (w.fretAge < 1200) { const float x = (float)w.fretAge++ / 110.f, tick = x * x * std::exp(2 - 2 * x), nz = r.b(), h = nz - w.sq.p(nz); y *= 1 - .22f * tick; y += h * tick * .0045f * noise * (home[s] < 3 ? 1.6f : .4f); }      /* it swells and fades: a jump would click */
            if (w.dull > 0) y += .45f * w.dull * (w.dl.p(y) - y); w.dl.z += w.dull > 0 ? 0 : w.dl.a * (y - w.dl.z);
            if (w.swell != w.swellTo) { w.swell += (w.swellTo - w.swell) * .0009f; } y *= w.swell;
            if (w.fin > 1e-5f) { y += w.fb.p(r.b()) * w.fin; w.fin *= w.finK; }
            if (w.fadeK > 0) { w.fade -= w.fadeK; if (w.fade <= 0) { w.on = false; continue; } }
            y *= w.g * w.fade * w.fade; if (w.palm) y = (std::tanh(1.6f * y + .18f) - .1781f) * .82f;      /* the pick hits the pickup harder than an open string */
            w.level += (std::abs(y) - w.level) * .0012f; if (w.age < 12000) w.top = std::max(w.top, w.level); w.age++; if (w.age > 4800 && (w.eL < 1e-5f || w.level < 1.2e-5f)) { w.on = false; continue; }
            if ((w.age & 31) == 0 && &w == &now(s) && w.pan != panTo[s]) { w.pan += (panTo[s] - w.pan) * .10f; if (std::fabs(panTo[s] - w.pan) < .004f) w.pan = panTo[s]; side(w); } one[s] += y; L += y * w.gl; R += y * w.gr;
        }
    }
    float one[NS] = {}, besides = 0;      /* each string alone; and what is no string: knocks, squeaks */
    void tick(float &L, float &R)
    {
        rock(); for (int c = 0; c < 17; c++) bendNow[c] += (bend[c] - bendNow[c]) * .004f; for (int s = 0; s < NS; s++) if (later[s].wait > 0 && --later[s].wait == 0) if (Voice &w = now(s); w.on && w.fadeK == 0) { const Later l = later[s]; if (!slide(s, l.note, l.seconds)) step(s, l.note, l.seconds); }
        float y = struckDead(); L = R = 0; for (int s = 0; s < NS; s++) { one[s] = 0; if (v[s][0].on || v[s][1].on) string(s, L, R); }
        if (squeak > 1e-6f) { const float n = r.b() * .12f; y += sqF.p(n) * squeak; squeak *= sqK; } besides = y; L += y; R += y;
    }
};
}
