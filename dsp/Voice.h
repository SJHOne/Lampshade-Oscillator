#pragma once
#include "Things.h"
#include <xmmintrin.h>

namespace lamp
{
struct Pair { double left = 0, right = 0; void add (Pair p, double g = 1) { left += g * p.left; right += g * p.right; } };

/** How it is struck. The middle of each amount, 1, is as measured. */
struct Strike
{
    int kind = 0; double place = 0, edge = 0.9, hard = 0.6 /* 0 felt, 1 metal */, pitch = 1, ring = 1, shimmer = 1, knock = 1;
    double force = -1;              // of a gong or cymbal: how far a hard blow wakes the high tones. Below 0, as hard says
    bool tape = true;               // one recording at another speed for each note; otherwise a bigger or smaller thing is struck
    double cut = 0, rise = 0;       // seconds taken off the start, and how slowly it is faded up from there
};
/** The twelve oscillators: a level for each, on top of what the analysis found. */
struct Bank { std::array<double, 12> level {}; int wave = 0; double rise = 1, fall = 3; };

/** The twelve strongest partials: the six pairs that are loudest a quarter of a second in, once the knock has gone. */
struct Partial { double hertz = 0, much = 0; int mode = 0, which = 0; };
inline std::array<Partial, 12> twelve (const Strike& s)
{
    const auto& t = thing (s.kind); std::vector<std::pair<double, Partial>> all; double top = 1e-12;
    for (int i = 0; i < (int) t.modes.size(); ++i) for (int j = 0; j < 2; ++j) { const auto& m = t.modes[(size_t) i]; const double mid = (m.low + m.high) / 2; all.push_back ({ m.much * std::hypot (std::pow (10, -0.75 / m.dieLow), std::pow (10, -0.75 / m.dieHigh)), { mid + (j ? 1 : -1) * (m.high - m.low) / 2 * s.shimmer, 0, i, j } }); }
    std::stable_sort (all.begin(), all.end(), [] (auto& a, auto& b) { return a.first > b.first; }); std::array<Partial, 12> v; for (size_t i = 0; i < 12 && i < all.size(); ++i) v[i] = all[i].second;
    std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return a.hertz < b.hertz; });
    const double cut = 350 * std::pow (40.0, s.hard); for (auto& p : v) { const auto& m = t.modes[(size_t) p.mode]; p.much = m.much * struck (t, m, p.which, s.place, s.edge) * woken (m, p.hertz, s.hard, cut); top = std::max (top, p.much); }
    for (auto& p : v) p.much = std::pow (p.much / top, 0.55); return v;          // evened out, as a hand on the levels would
}

/** Waves with as many harmonics as the pitch leaves room for. */
struct Waves
{
    static constexpr int size = 2048; std::array<std::array<std::vector<float>, 8>, 3> table;
    Waves()
    {
        for (int w = 0; w < 3; ++w) for (int h = 0; h < 8; ++h)
        {
            auto& t = table[(size_t) w][(size_t) h]; t.resize (size + 1); double sum = 0;
            for (int k = 1; k <= 2 * h + 1; k += 2) { const double a = k == 1 ? 1 : w == 0 ? 0 : w == 1 ? (k % 4 == 1 ? 1.0 : -1.0) / (k * k) : 1.0 / k; sum += a * a; for (int i = 0; i <= size; ++i) t[(size_t) i] += (float) (a * std::sin (2 * pi * k * i / size)); }
            for (auto& v : t) v = (float) (v / std::sqrt (sum));
        }
    }
    static const Waves& get() { static const Waves w; return w; }
};

/** One note: the strike, kept as its partials so that time in it can run at any speed and backwards, and twelve steady oscillators. */
class Voice
{
public:
    static constexpr int most = 384, few = 60;
    void start (const Strike& p, const Bank& b, double ratio, double loud, double sampleRate, bool backwards, double seconds, uint32_t luck)
    {
        const auto& t = thing (p.kind); rate = sampleRate; over = backwards; speed = p.tape ? ratio : 1; tone = t.tone * ratio; gone = false; fading = -1; tick = 0; age = 0; peak = 0; carrier = 0; count = 0; last = -1; cutTo = p.cut; rise = p.rise; const double size = p.tape ? 1 : ratio, cut = 350 * std::pow (40.0, p.hard);
        struct One { double f, die, a, start, side, grow = 0; }; std::vector<One> ones; ones.reserve (most); double sum = 0;
        for (size_t i = 0; i < t.modes.size(); ++i) for (int j = 0; j < 2; ++j)
        {
            const auto& m = t.modes[i]; const double f = ((m.low + m.high) / 2 + (j ? 1 : -1) * (m.high - m.low) / 2 * p.shimmer) * size, a = m.much * struck (t, m, j, p.place, p.edge) * woken (m, f, p.force < 0 ? p.hard : p.force, cut), side = 0.5 + 0.3 * std::sin (2 * pi * (double) i * 0.31) + 0.03 * (j * 2 - 1) * (double) (i % 3);
            if (f * speed < rate * 0.45) { ones.push_back ({ f, 6.9078 / ((j ? m.dieHigh : m.dieLow) * p.ring), a, 0, side, m.grow }); sum += a * a; }
        }
        // The knock: many small modes that die at once.
        const double all = std::sqrt (sum) + 1e-9; Random q; q.s = 77u + 13u * (uint32_t) p.kind; const double bump = t.knock * p.knock * (1.6 - 0.67 * p.edge);
        for (int i = 0; i < few; ++i) { const double f = t.knockFrom * std::exp (q.even() * std::log (13000 / t.knockFrom)), a = 0.036 * bump * all * (0.2 + 0.8 * q.even()) / (1 + (f / cut) * (f / cut)), d = 6.9078 / (0.04 + 0.24 * q.even()), begin = 2 * pi * q.even(); if (f * speed < rate * 0.45 && a > 1e-5 * all) ones.push_back ({ f, d, a, begin, 0.5 }); }
        std::sort (ones.begin(), ones.end(), [] (const One& a, const One& b) { return a.die < b.die; }); if ((int) ones.size() > most) ones.resize (most);
        // What is left without the strike is turned up again.
        double after = 0; woke = std::pow (std::clamp (p.hard, 0.0, 1.0), 1.7); grows = false; for (auto& o : ones) { const double v = o.a * std::exp (-o.die * (cutTo + rise / 2)); after += v * v; } const double more = cutTo + rise > 0 ? std::clamp (all / std::sqrt (after + 1e-12), 1.0, 4.0) : 1;
        const double scale = 0.30 * loud * more / all, T = over ? std::max (0.05, seconds) * speed + cutTo : cutTo; now = T; touch = 0.30 * loud * 0.33 * p.hard * bump; touchLow = 1 - std::exp (-2 * pi * std::min (cut, rate * 0.4) / rate); grit = {}; grit.s = 91u + luck; smooth = 0;
        for (auto& o : ones) { const auto n = (size_t) count++; const double a = o.a * scale * std::exp (-o.die * T), w = 2 * pi * o.f * T + o.start; hz[n] = o.f; die[n] = o.die; x[n] = (float) (a * std::sin (w)); y[n] = (float) (a * std::cos (w)); left[n] = (float) std::sqrt (1 - o.side); right[n] = (float) std::sqrt (o.side); slow[n / 4] = n % 4 ? std::min (slow[n / 4], (float) o.grow) : (float) o.grow; grows |= o.grow > 0; }
        for (size_t k = 0; k < slow.size(); ++k) { grown[k] = (float) fed (k, T); feed[k] = 0; }
        while (count % 4) { const auto n = (size_t) count++; hz[n] = 0; die[n] = 1; x[n] = y[n] = left[n] = right[n] = 0; }
        // The oscillators.
        const auto v = twelve (p); double power = 0; for (auto& o : v) power += o.much * o.much; for (size_t i = 0; i < 12; ++i) { osc[i] = v[i].hertz * ratio; amp[i] = 0.20 * loud * v[i].much / std::sqrt (power + 1e-9); turn[i] = std::fmod (0.159 * (double) i, 1.0); const double side = 0.5 + 0.4 * std::sin ((double) i * 2.4); oscLeft[i] = std::sqrt (1 - side); oscRight[i] = std::sqrt (side); }
        wave = std::clamp (b.wave, 0, 2); swell = 0; letGo = false; steady = true;
    }
    bool sounding() const { return ! gone || steady; }
    /** The key is up: the oscillators fade. */
    void release() { letGo = true; }
    /** The blade, for both. */
    void cut (double seconds = 0.004) { if (sounding() && fading < 0) { fading = 1; fade = 1 / std::max (1.0, seconds * rate); } }
    double loudness() const { return sounding() ? peak : 0; }
    double hertzNow() const { return tone * bent; }
    double agedSeconds() const { return age / rate; }

    void next (double bend, const Bank& bank, const std::array<double, 12>& drift, bool wanted, Pair& hit, Pair& built)
    {
        if (! sounding()) return;
        if (tick == 0) control (bend, bank, drift, wanted);
        tick = (tick + 1) % 16; ++age; double l = 0, r = 0, L = 0, R = 0;
        if (! gone)
        {
            __m128 a = _mm_setzero_ps(), b = a;
            if (grows) for (int i = 0; i < count; i += 4)
            {
                // The same, with each four fed as the metal passes its energy upwards.
                const auto n = (size_t) i, k = n / 4; const __m128 X = _mm_loadu_ps (&x[n]), Y = _mm_loadu_ps (&y[n]), C = _mm_loadu_ps (&c[n]), S = _mm_loadu_ps (&s[n]), nx = _mm_add_ps (_mm_mul_ps (X, C), _mm_mul_ps (Y, S)), z = _mm_mul_ps (nx, _mm_set1_ps (grown[k] += feed[k]));
                _mm_storeu_ps (&y[n], _mm_sub_ps (_mm_mul_ps (Y, C), _mm_mul_ps (X, S))); _mm_storeu_ps (&x[n], nx); a = _mm_add_ps (a, _mm_mul_ps (z, _mm_loadu_ps (&left[n]))); b = _mm_add_ps (b, _mm_mul_ps (z, _mm_loadu_ps (&right[n])));
            }
            else for (int i = 0; i < count; i += 4)
            {
                const auto n = (size_t) i; const __m128 X = _mm_loadu_ps (&x[n]), Y = _mm_loadu_ps (&y[n]), C = _mm_loadu_ps (&c[n]), S = _mm_loadu_ps (&s[n]), nx = _mm_add_ps (_mm_mul_ps (X, C), _mm_mul_ps (Y, S));
                _mm_storeu_ps (&y[n], _mm_sub_ps (_mm_mul_ps (Y, C), _mm_mul_ps (X, S))); _mm_storeu_ps (&x[n], nx); a = _mm_add_ps (a, _mm_mul_ps (nx, _mm_loadu_ps (&left[n]))); b = _mm_add_ps (b, _mm_mul_ps (nx, _mm_loadu_ps (&right[n])));
            }
            alignas (16) float p[4], q[4]; _mm_store_ps (p, a); _mm_store_ps (q, b); l = (double) p[0] + p[1] + p[2] + p[3]; r = (double) q[0] + q[1] + q[2] + q[3];
            if (now >= 0 && now < 0.006) { smooth += touchLow * (grit.bell() - smooth); const double w = std::sin (pi * now / 0.006), v = touch * smooth * w * w; l += v; r += v; }
            double g = now < 0.006 ? 1 - std::exp (-std::max (0.0, now) / 0.0006) : 1; if (now < cutTo + rise) { const double q1 = std::sin (pi / 2 * std::max (0.0, (now - cutTo) / rise)); g *= q1 * q1; } else if (cutTo > 0 && now < cutTo + 0.002) g *= std::max (0.0, (now - cutTo) / 0.002);
            l *= g; r *= g; now += (over ? -1 : 1) * step; if (over && now <= cutTo) gone = true;
        }
        if (steady)
        {
            const double e = swell * swell * (3 - 2 * swell);
            for (size_t i = 0; i < 12; ++i) { if (table[i] == nullptr) continue; turn[i] += inc[i]; if (turn[i] >= 1) turn[i] -= 1; const double at = turn[i] * Waves::size; const auto k = (size_t) at; const double v = table[i][k] + (at - (double) k) * (table[i][k + 1] - table[i][k]); gain_[i] += 0.002 * (goal[i] - gain_[i]); L += v * gain_[i] * oscLeft[i]; R += v * gain_[i] * oscRight[i]; }
            L *= e; R *= e; swell += swellStep; if (swell >= 1) swell = 1; if (swell <= 0 && letGo) steady = false;
        }
        if (fading >= 0) { l *= fading; r *= fading; L *= fading; R *= fading; fading -= fade; if (fading <= 0) { gone = true; steady = false; } }
        peak = std::max (std::max (std::abs (l) + std::abs (L), std::abs (r) + std::abs (R)), peak * 0.9997); hit.add ({ l, r }); built.add ({ L, R });
    }
    double carrier = 0;             // the turn of a ring modulator that follows this note
private:
    /** How far four tones have been fed by this time in the strike. A hard beater wakes them at once. */
    double fed (size_t k, double t) const { return slow[k] > 0 ? woke + (1 - woke) * (1 - std::exp (-std::max (0.0, t) / slow[k])) : 1; }
    void control (double bend, const Bank& bank, const std::array<double, 12>& drift, bool wanted)
    {
        bent = bend; const double go = speed * bend; step = go / rate;
        if (std::abs (go / last - 1) > 1e-6)
        {
            last = go; const double way = over ? -1 : 1; for (int i = 0; i < count; ++i) { const auto n = (size_t) i; const double w = 2 * pi * hz[n] * step; if (w > 2.9) { c[n] = s[n] = 0; continue; } const double q = std::exp (-way * die[n] * step); c[n] = (float) (q * std::cos (w)); s[n] = (float) (way * q * std::sin (w)); }
        }
        if (grows) for (size_t k = 0; k < (size_t) (count + 3) / 4; ++k) feed[k] = (float) ((fed (k, now + (over ? -16 : 16) * step) - grown[k]) / 16);
        if (++rest >= 32 && ! over)
        {
            rest = 0; const auto quiet = [&] (int i) { const auto n = (size_t) i; return std::abs (x[n]) + std::abs (y[n]) < 1.5e-5f; };
            while (count > 0 && quiet (count - 1) && quiet (count - 2) && quiet (count - 3) && quiet (count - 4)) count -= 4;
            if (count == 0 && now > 0.02) gone = true;
        }
        if (! steady) return; if (! wanted && age < 32) { steady = false; return; }          // the oscillators are turned down: no need of them
        swellStep = letGo ? -1 / std::max (0.004 * rate, bank.fall * rate) : 1 / std::max (0.004 * rate, bank.rise * rate); const auto& w = Waves::get().table[(size_t) wave];
        for (size_t i = 0; i < 12; ++i) { const double f = osc[i] * bend; inc[i] = f / rate; const int room = (int) ((rate * 0.45 / std::max (1.0, f) - 1) / 2); table[i] = f < rate * 0.45 ? w[(size_t) std::clamp (room, 0, 7)].data() : nullptr; goal[i] = amp[i] * bank.level[i] * drift[i]; if (age <= 1) gain_[i] = goal[i]; }
    }
    std::array<float, most + 4> x {}, y {}, c {}, s {}, left {}, right {}; std::array<float, most / 4 + 1> slow {}, grown {}, feed {}; std::array<double, most + 4> hz {}, die {};
    std::array<double, 12> osc {}, amp {}, turn {}, inc {}, goal {}, gain_ {}, oscLeft {}, oscRight {}; std::array<const float*, 12> table {}; Random grit;
    int count = 0, tick = 0, rest = 0, wave = 0; bool grows = false, gone = true, over = false, letGo = false, steady = false; double rate = 48000, speed = 1, tone = 433, bent = 1, step = 0, now = 0, last = -1, cutTo = 0, rise = 0, touch = 0, touchLow = 1, smooth = 0, swell = 0, swellStep = 0, fading = -1, fade = 0, peak = 0, age = 0, woke = 1;
};
}
