#pragma once
#include "Voice.h"
#include "Treatment.h"

namespace lamp
{
struct Settings
{
    Strike strike; Bank bank; double struck = 1, rebuilt = 0, vary = 0, drift = 0, driftSpeed = 1; bool cutAtRelease = false, over = false; double chop = 0;     // seconds; 0 is off
    struct { bool on = false, follow = true; double hz = 187, ratio = 1.5, much = 1; } ring;
    struct { bool on = false; double low = 30, high = 8000; } filter;
    double drive = 0, wobble = 0, echo = 0, echoTime = 0.387, again = 0.45, plate = 0, plateTime = 3, output = 1, bend = 1;
    Settings() { bank.level.fill (1); }
};
/** The key that is nearest to a thing's own pitch is own: any other key plays it in tune. */
constexpr double own = -1;
inline double ratioFor (double note, const Strike& s) { return s.pitch * (note < 0 ? 1 : hertz (note) / thing (s.kind).tone); }

/** Tape, filter, echo and plate for one side. */
struct Chain
{
    Tape tape; Echo echo; Plate plate; std::array<Biquad, 2> filters;
    void prepare (double rate, double size) { tape.prepare (rate); echo.prepare (rate); plate.prepare (rate, size); for (auto& f : filters) f.clear(); }
};

class Engine
{
public:
    static constexpr int voices = 12;
    void prepare (double r) { rate = r; Waves::get(); reset(); }
    void reset()
    {
        for (auto& v : voice) v = {}; held.fill (-1); chance = {}; phase = 0; tick = 0; fresh = true; side[0].prepare (rate, 1); side[1].prepare (rate, 1.063); amount = {}; current = -1; struckCount = 0;
        for (size_t i = 0; i < 12; ++i) { from[i] = chance.even(); to[i] = chance.even(); way[i] = chance.even(); } wander.fill (1);
    }
    /** note: a key, or own. hard: how hard, 0 to 1, where 0.8 is as in the trials. for_: seconds until the oscillators are let go, or 0 to wait for the key. */
    void on (double note, double hard, const Settings& s, double for_ = 0)
    {
        int best = 0; double least = 1e9; for (int i = 0; i < voices; ++i) { const auto& v = voice[(size_t) i]; const double much = v.sounding() ? v.loudness() + 1 / (1 + v.agedSeconds()) : -1; if (much < least) { least = much; best = i; } }
        auto p = s.strike; double loud = 0.25 + 0.75 * hard / 0.8; p.hard = std::clamp (p.hard + 0.35 * (hard - 0.8), 0.0, 1.1); if (thing (p.kind).shape == Shape::dish) p.force = std::clamp (p.hard + 1.2 * (hard - 0.8), 0.0, 1.0);
        if (s.vary > 0) { p.place += 0.10 * s.vary * chance.bell(); p.place -= std::floor (p.place); p.hard = std::clamp (p.hard + 0.10 * s.vary * chance.bell(), 0.0, 1.1); loud *= 1 + 0.12 * s.vary * chance.bell(); }
        const auto b = (size_t) best; voice[b].start (p, s.bank, ratioFor (note, s.strike), loud, rate, s.over, s.chop > 0 ? s.chop : 4, s.vary > 0 ? 7u * ++struckCount : 0u); held[b] = for_ > 0 ? -1 : (int) note; until[b] = for_ > 0 ? for_ * rate : -1; left[b] = s.chop > 0 && ! s.over ? s.chop * rate : -1; current = best;
    }
    void off (int note, const Settings& s) { for (size_t i = 0; i < voices; ++i) if (held[i] == note) { held[i] = -1; voice[i].release(); if (s.cutAtRelease) voice[i].cut (0.012); } }
    void allOff() { for (auto& v : voice) v.cut(); held.fill (-1); }

    Pair next (const Settings& s)
    {
        if (tick == 0) control (s);
        tick = (tick + 1) % 16; phase += s.ring.hz / rate; phase -= std::floor (phase); const double shared = std::sin (2 * pi * phase); Pair plain, rung; const bool rings = s.ring.on || amount[0] > 1e-4;
        for (size_t i = 0; i < voices; ++i)
        {
            auto& v = voice[i]; if (! v.sounding()) continue;
            if (left[i] >= 0 && --left[i] <= 0) { v.cut(); left[i] = -1; } if (until[i] >= 0 && --until[i] <= 0) { v.release(); until[i] = -1; }
            Pair hit, built, both; v.next (bend, s.bank, wander, s.rebuilt > 0, hit, built); both.add (hit, amount[8]); both.add (built, amount[9]); plain.add (both); if (! rings) continue;
            double c = shared; if (s.ring.follow) { v.carrier += v.hertzNow() * s.ring.ratio / rate; v.carrier -= std::floor (v.carrier); c = std::sin (2 * pi * v.carrier); } rung.add (both, c);
        }
        return { through (side[0], plain.left, rung.left, s), through (side[1], plain.right, rung.right, s) };
    }
    int sounding() const { int n = 0; for (auto& v : voice) n += v.sounding(); return n; }
    double loudness() const { double m = 0; for (auto& v : voice) m = std::max (m, v.loudness()); return m; }
    double hertzNow() const { return current >= 0 && voice[(size_t) current].sounding() ? voice[(size_t) current].hertzNow() : 0; }
    double wandering (int i) const { return wander[(size_t) i]; }
private:
    double through (Chain& k, double plain, double rung, const Settings& s)
    {
        double y = plain + amount[0] * (1.4 * rung - plain);
        if (amount[1] > 1e-4) { double f = y; for (auto& b : k.filters) f = b.next (f); y += amount[1] * (f - y); }
        { const double t = k.tape.next (y * 2, amount[7]); if (amount[2] > 1e-4) y += amount[2] * (0.5 * t * makeup - y); }
        const double dry = y; y += amount[3] * k.echo.next (dry, s.echoTime, s.again) + amount[4] * 0.16 * k.plate.next (dry); y *= amount[5];
        const double m = std::abs (y); return m < 0.7 ? y : std::copysign (0.7 + 0.3 * std::tanh ((m - 0.7) / 0.3), y);
    }
    void control (const Settings& s)
    {
        const double k = fresh ? 1 : towards (0.015, rate / 16), goal[] = { s.ring.on ? s.ring.much : 0.0, s.filter.on ? 1.0 : 0.0, s.drive > 0 || s.wobble > 0 ? 1.0 : 0.0, s.echo, s.plate, s.output, s.drive, s.wobble, s.struck, s.rebuilt }; fresh = false;
        for (size_t i = 0; i < amount.size(); ++i) amount[i] += k * (goal[i] - amount[i]); bend += k * (s.bend - bend);
        // A hand on each level: from one place to another, now quickly and now slowly.
        for (size_t i = 0; i < 12; ++i) { way[i] += s.driftSpeed * (0.19 + 0.021 * (double) i) * 16 / rate; if (way[i] >= 1) { way[i] -= std::floor (way[i]); from[i] = to[i]; to[i] = chance.even(); } const double e = way[i] * way[i] * (3 - 2 * way[i]), h = from[i] + e * (to[i] - from[i]); wander[i] = 1 - s.drift + s.drift * 1.9 * h * h; }
        const double d = 0.3 + 2.4 * amount[6]; makeup = 1 + 1.3 * amount[6];
        for (auto& q : side) { q.tape.set (d, mix (12000, 4200, std::min (1.0, amount[6]))); q.plate.last (s.plateTime); if (s.filter.on || amount[1] > 1e-4) { auto z = [] (Biquad& b, auto set) { const double a = b.z1, c = b.z2; set (b); b.z1 = a; b.z2 = c; }; z (q.filters[0], [&] (Biquad& b) { high (b, s.filter.low); }); z (q.filters[1], [&] (Biquad& b) { b.low (s.filter.high, rate); }); } }
    }
    void high (Biquad& b, double f) const { const double w = 2 * pi * std::min (f, rate * 0.45) / rate, c = std::cos (w), a = std::sin (w) / 1.41421356; b.set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + a, -2 * c, 1 - a); }

    std::array<Voice, voices> voice; std::array<int, voices> held {}; std::array<double, voices> left {}, until {}; Random chance; Chain side[2]; std::array<double, 10> amount {}; std::array<double, 12> from {}, to {}, way {}, wander {};
    double rate = 48000, phase = 0, bend = 1, makeup = 1; int tick = 0, current = -1; uint32_t struckCount = 0; bool fresh = true;
};
}
