/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (MOLLOCH) */
/* What stands between the guitar and the ear: the tone knob and the drive pedal in front, the amp with its speaker, tremolo, delay and hall behind it. */
#pragma once
#include "voice.h"
namespace ml {
/* 4 x oversampling for everything that distorts */
struct Over { Biq up[2], dn[2]; void prepare() { for (int i = 0; i < 2; i++) { up[i].set(Biq::LOW, 17000, i ? 1.3 : .54, 0, SR * 4); dn[i].set(Biq::LOW, 17000, i ? 1.3 : .54, 0, SR * 4); up[i].clear(); dn[i].clear(); } }
    template <class F> float run(float x, F f) { float o = 0; for (int k = 0; k < 4; k++) { float u = k == 0 ? x * 4 : 0; for (auto &b : up) u = b.p(u); u = f(u); for (auto &b : dn) u = b.p(u); if (k == 3) o = u; } return o; } };
/* the drive pedal, set by his own recordings with it: a soft first stage that gives way early, a second that holds; tight below, rounded above. As a table over u / (1 + |u|) */
struct Bite { static constexpr int N = 4096; float t[N + 2];
    Bite() { auto one = [](double u) { return u / std::pow(1 + std::pow(std::fabs(u), .8), 1.25); }; const double of = one(.096); for (int i = 0; i < N + 2; i++) { const double s = std::min(.9999, std::max(-.9999, 2. * i / N - 1)), u = s / (1 - std::fabs(s)); double y = 2.694 * (one(u + .096) - of); y /= std::sqrt(1 + y * y); t[i] = (float)y; } }
    float at(float u) const { const float p = (u / (1 + std::fabs(u)) + 1) * (N / 2); const int i = std::min(N, std::max(0, (int)p)); return t[i] + (t[i + 1] - t[i]) * (p - (float)i); } };
struct Front {      /* one guitar's way to the amp: its tone knob, the pedal */
    LP1 cut; Biq hump, lo, mid, dc, top[2], eq[3]; float tone = 1, now = 0, g = 1, m = 0; Over od; Bite bite;
    void prepare() { cut.z = 0; hump.clear(); od.prepare(); lo.set(Biq::HIGH, 155.2, .443); mid.set(Biq::BELL, 1816, .7, -1.55); dc.set(Biq::HIGH, 25, .7); top[0].set(Biq::LOW, 3045, .754); top[1].set(Biq::LOW, 4973, .6); eq[0].set(Biq::BELL, 400, 1.4, 3.5); eq[1].set(Biq::BELL, 1600, 1.4, -3.5); eq[2].set(Biq::BELL, 5150, 1.9, 9); for (auto *b : { &lo, &mid, &dc, &top[0], &top[1], &eq[0], &eq[1], &eq[2] }) b->clear(); knob(1); now = -1; m = 0; }
    void knob(float t) { tone = t; cut.f(260 * std::pow(40., t)); hump.set(Biq::BELL, 700, 1.2, 4.5 * std::max(0.f, 1 - t * 1.6f)); }
    /* the middle is his setting; the pedal comes in over the first third, from there on there is more and more of it */
    void drive(float d) { if (std::fabs(d - now) < .0005f) return; now = d; g = 9.091f * std::pow(5.f, 2 * d - 1); }
    void wait() { m = std::min(1.f, now * 3); }      /* on before the string sounds */
    /* what the pedal takes away in level is given back behind the amp, so the knob changes the sound and hardly the loudness */
    static float loud(float d) { const float c = std::min(1.f, d * 4.5f), z = (d - .17f) / .35f; return std::pow(10.f, 4.8f * c * c * (3 - 2 * c) * std::exp(-z * z) / 20); }
    float p(float x)
    {
        if (tone < .995f) x = hump.p(cut.p(x));
        const float to = std::min(1.f, now * 3); m += (to - m) * .0009f; if (m < .0005f && to <= 0) { m = 0; return x; }
        const float b = lo.p(x); float y = dc.p(od.run(mid.p(b) * g, [this](float u) { return bite.at(u); })); for (auto &q : top) y = q.p(y); for (auto &q : eq) y = q.p(y); y = y * .246f + (x - b) * .089f; const float c = m * m * (3 - 2 * m); return x + (y - x) * c;
    }
};
/* the tone of the drive, behind it: down it takes the fizz away, up it bites; in the middle it is not there, and the less drive there is, the less it does */
struct Shade { Biq a, b; float db = 0, make = 1; bool on = false;
    void prepare() { a.clear(); b.clear(); db = 0; on = false; }
    void set(float t, float drive)      /* once a block */
    {
        const float c = std::min(1.f, drive * 3), to = (t < .5f ? 30.f : 22.f) * (t - .5f) * c * c * (3 - 2 * c); if (!on && std::fabs(to) < .01f) return;
        db += (to - db) * .06f; if (std::fabs(to) < .01f && std::fabs(db) < .01f) { prepare(); make = 1; return; }
        on = true; a.set(Biq::HIGHSHELF, db < 0 ? 1500 : 2300, .6, db); b.set(Biq::BELL, 520, .7, -.12 * db); make = db < 0 ? std::pow(10.f, .06f * db / 20) : 1;
    }
    float p(float x) { return on ? b.p(a.p(x)) * make : x; }
};
struct Amp {
    Biq hp, dc, cab[7], eq[3]; Over ov; float drive = .381f, make = 2.75f, sag = 0, g0 = .381f, m0 = 2.75f;
    void box(float var)      /* no two speakers are the same */
    {
        cab[0].set(Biq::HIGH, 40, .8); cab[1].set(Biq::BELL, 117.2 * var, .8, -7.57); cab[2].set(Biq::BELL, 448.2 * var, .7, -7.38); cab[3].set(Biq::BELL, 1307 * var, .8, -8.6); cab[4].set(Biq::LOW, 5000 * var, .61); cab[5].set(Biq::LOW, 6250 * var, .6); cab[6].set(Biq::HIGHSHELF, 7500, .7, -5);
    }
    void prepare(float var)
    {
        hp.set(Biq::HIGH, 38, .7); dc.set(Biq::HIGH, 30, .7); ov.prepare(); sag = 0; box(var); for (auto &b : cab) b.clear(); for (auto &b : eq) b.clear(); hp.clear(); dc.clear(); stack(.5f, .5f, .5f); drive = g0; make = m0;
    }
    void stack(float b, float m, float t) { eq[0].set(Biq::LOWSHELF, 150, .7, 18 * (b - .5f)); eq[1].set(Biq::BELL, 720, .6, 16 * (m - .5f)); eq[2].set(Biq::HIGHSHELF, 1900, .7, 20 * (t - .5f)); }
    void gain(float k) { const float d = .118f * std::pow(130.f, k - .2f); g0 = 3.2f * std::max(.03f, d); m0 = 3.3f * std::pow(d / .118f, d > .118f ? -.70f : -.97f) * (k > .6f ? 1 + 1.25f * std::pow((k - .6f) / .4f, 1.5f) : 1.f); }      /* .2: the clean tone of the examples */
    float p(float x)
    {
        drive += (g0 - drive) * .0006f; make += (m0 - make) * .0006f; x = hp.p(x) * drive; const float e = std::fabs(x); sag += (e - sag) * (e > sag ? .002f : .00012f); x /= 1 + .035f * sag + .20f * std::max(0.f, sag - .5f);
        float o = dc.p(ov.run(x, [](float u) { const float y = std::tanh(u + .18f) - .17808f; return y - .08f * y * y * y; })); for (auto &b : cab) o = b.p(o); for (auto &b : eq) o = b.p(o); return o * make;
    }
};
/* the tremolo, as in NACHTEULE: the sound sways between left and right, or (mono) swells and fades as in an old amp. It sits behind the amp and before delay and hall, so the room stands still while the guitar sways. Depth 0 lets everything through untouched */
struct Sway {
    double ph = 0; float w = 0, rate = 1, depth = 0, to = 0, mono = 0, monoTo = 0, k = .01f; int wave = 3;
    void prepare() { ph = 0; w = 0; depth = 0; mono = monoTo; }
    void set(float hz, float d, int shape, bool m) { rate = std::min(20.f, std::max(.02f, hz)); to = d; wave = shape; monoTo = m ? 1.f : 0.f; k = (float)std::min(1., 2 * PI * std::max(60., rate * 4.) / SR); }
    float at() const { return w; }
    void run(float &l, float &r)
    {
        mono = depth < 1e-4f ? monoTo : mono + (monoTo - mono) * .0012f; depth += (to - depth) * .0012f; if (depth < 1e-4f && to <= 0) { depth = 0; ph = 0; w = 0; return; }      /* the wheel comes up: it always begins in the middle */
        ph += rate / SR; ph -= std::floor(ph); const float x = wave == 0 ? (ph < .5 ? 1.f : -1.f) : wave == 1 ? (float)(2 * ph - 1) : wave == 2 ? (float)(ph < .25 ? 4 * ph : ph < .75 ? 2 - 4 * ph : 4 * ph - 4) : (float)std::sin(2 * PI * ph); w += (x - w) * k;
        const float a = (1 + depth * w) * .785398f, gl = 1.414214f * std::cos(a), gr = 1.414214f * std::sin(a), m = 1 - depth * (.5f + .5f * w) * .92f; l *= gl * (1 - mono) + m * mono; r *= gr * (1 - mono) + m * mono;
    }
};
/* what the room does with it. The delay as in a rack of the eighties: dark, every echo darker, the clock wavers a little, on both sides alike. The plate: 23 ms of nothing, then a wash that melts; its lines sway slowly, so nothing rings on one note.
 * Nothing moves from side to side by itself. */
struct Behind {
    static constexpr int ND = 1 << 18, NL = 8, M = 1 << 13; std::vector<float> d[2]; int w = 0; double lfo = 0, time = 24000, timeTo = 24000; LP1 dark[2]; Biq thin[2]; float delay = 0, rep = .5f, hall = 0;
    std::vector<float> t[NL], pre, ap[2][4]; int tw = 0, pi = 0, ai[4] = {}; LP1 damp[NL]; Biq low[2]; float g[NL] = {}, dec = -1; double sway[NL] = {}; int still = 1 << 20;
    static int len(int k) { static const int n[NL] = { 1931, 2389, 2843, 3329, 3907, 4483, 5189, 5987 }; return n[k]; } static int al(int k) { static const int n[4] = { 223, 367, 547, 811 }; return n[k]; }
    void prepare()
    {
        for (int k = 0; k < 2; k++) { d[k].assign(ND, 0.f); dark[k].f(2100); dark[k].z = 0; thin[k].set(Biq::HIGH, 130, .7); thin[k].clear(); low[k].set(Biq::HIGH, 150, .7); low[k].clear(); for (int q = 0; q < 4; q++) ap[k][q].assign((size_t)(al(q) + k * 18), 0.f); }
        for (int k = 0; k < NL; k++) { t[k].assign(M, 0.f); damp[k].f(3300); damp[k].z = 0; sway[k] = k * .785; } pre.assign((size_t)(.023 * SR), 0.f); std::fill(ai, ai + 4, 0); w = tw = pi = 0; lfo = 0; time = timeTo; dec = -1; delay = hall = 0; side[0] = side[1] = 0; still = 1 << 20; plate(.4f);
    }
    void plate(float x) { if (std::fabs(x - dec) < .002f) return; dec = x; const double t60 = .7 * std::pow(26., x); for (int k = 0; k < NL; k++) g[k] = (float)std::pow(10, -3. * len(k) / (t60 * SR)); }      /* .7 to 18 seconds */
    void echo(double seconds) { timeTo = std::min((double)ND - 4096, std::max(480., seconds * SR)); }
    /* de, ha: how much of each is heard; re: how much of every echo comes back */
    void run(float &l, float &r, float de, float re, float ha)
    {
        delay += (de - delay) * .0008f; hall += (ha - hall) * .0008f; rep += (re - rep) * .0008f; w = (w + 1) & (ND - 1);
        if (delay > .001f) {
            if (std::fabs(timeTo - time) > .5) time += (timeTo - time) * .00012; lfo += 2 * PI * .43 / SR; if (lfo > 2 * PI) lfo -= 2 * PI; const double p = w - time - 34 * std::sin(lfo); const int n = (int)std::floor(p); const float f = (float)(p - n); float x[2];
            for (int k = 0; k < 2; k++) x[k] = d[k][(size_t)(n & (ND - 1))] * (1 - f) + d[k][(size_t)((n + 1) & (ND - 1))] * f; const float fb = .92f * rep; auto tape = [](float u) { return u / std::sqrt(1 + .35f * u * u); };
            d[0][(size_t)w] = thin[0].p(dark[0].p(tape(l + x[0] * fb))); d[1][(size_t)w] = thin[1].p(dark[1].p(tape(r + x[1] * fb))); const float q = delay * (.35f + .75f * delay); l += x[0] * q; r += x[1] * q;
        } else d[0][(size_t)w] = d[1][(size_t)w] = 0;
        if (hall > .001f) {
            const float x = pre[(size_t)pi]; pre[(size_t)pi] = .5f * (l + r); if (++pi >= (int)pre.size()) pi = 0; float y[2]; for (int k = 0; k < 2; k++) { y[k] = low[k].p(x); for (int q = 0; q < 4; q++) { auto &a = ap[k][q]; const size_t at = (size_t)((ai[q]) % (int)a.size()); const float b = a[at], o = b - .64f * y[k]; a[at] = y[k] + .64f * o; y[k] = o; } } for (int q = 0; q < 4; q++) ai[q] = (ai[q] + 1) % ((al(q)) * (al(q) + 18));
            tw = (tw + 1) & (M - 1); float o[NL], s = 0; static const double rate[NL] = { .11, .17, .23, .13, .29, .19, .31, .37 };
            for (int k = 0; k < NL; k++) { if ((tw & 15) == 0) { sway[k] += 16 * 2 * PI * rate[k] / SR; if (sway[k] > 2 * PI) sway[k] -= 2 * PI; at[k] = (float)(len(k) + 11 * std::sin(sway[k])); } far[k] += (at[k] - far[k]) * .004f; const float p = (float)tw - far[k]; const int n = (int)std::floor(p); const float f = p - (float)n; o[k] = damp[k].p(t[k][(size_t)(n & (M - 1))] * (1 - f) + t[k][(size_t)((n + 1) & (M - 1))] * f) * g[k]; s += o[k]; }
            s *= .25f; for (int k = 0; k < NL; k++) t[k][(size_t)tw] = y[k & 1] * .34f + o[k] - s;
            const float q = hall * (.45f + 1.05f * hall) * lift, u = (o[0] + o[2] - o[4] + o[6] * .8f + o[7] * .6f) * q, v = (o[1] + o[3] - o[5] + o[7] * .8f + o[6] * .6f) * q;
            side[0] += (u * u - side[0]) * .00026f; side[1] += (v * v - side[1]) * .00026f; const float both = .5f * (side[0] + side[1]) + 1e-12f, a0 = std::min(3.f, std::sqrt(both / (side[0] + .02f * both + 1e-13f))), a1 = std::min(3.f, std::sqrt(both / (side[1] + .02f * both + 1e-13f))); const float L = u * a0, R = v * a1; l += .9f * L + .1f * R; r += .9f * R + .1f * L;      /* one long note lives in few of the plate's resonances, and each side has others: the two are held equally loud, so it never leans to one side */
        }
    }
    float at[NL] = { 1931, 2389, 2843, 3329, 3907, 4483, 5189, 5987 }, far[NL] = { 1931, 2389, 2843, 3329, 3907, 4483, 5189, 5987 }, lift = 1.35f, side[2] = {};
    /* is there still something in the room? */
    float left() const { float a = 0; if (hall > .001f) for (int k = 0; k < NL; k++) for (int i = 0; i < M; i += 97) a = std::max(a, std::fabs(t[k][(size_t)i])); if (delay > .001f) for (int i = 0; i < ND; i += 211) a = std::max(a, std::fabs(d[0][(size_t)i])); return a; }
};
}
