#pragma once
#include "Common.h"

namespace lamp
{
/** Two tones that would be one if the thing were perfectly round. n: waves round the rim (or along a tube, or across a plate, with m the other way).
    die: seconds to fall by 60 dB. much: how strong when struck at the place where it was measured.
    grow: seconds in which it is fed by the tones below it, as in gongs and cymbals. soft: how many dB weaker it is under the softest blow. */
struct Mode { int n, m; double low, high, dieLow, dieHigh, much, grow = 0, soft = 0; };
enum class Shape { round, tube, sheet, dish };
inline bool circular (Shape s) { return s == Shape::round || s == Shape::dish; }
struct Thing { const char* name; Shape shape; double tone, knockFrom, knock; std::vector<Mode> modes; };
constexpr int things = 10;

inline std::vector<Mode> series (double tone, double split, std::initializer_list<std::array<double, 4>> rows)      // waves, ratio, seconds, strength
{
    std::vector<Mode> v; for (auto& r : rows) { const double f = tone * r[1], d = f * split / 2; v.push_back ({ (int) r[0], 0, f - d, f + d, r[2], r[2] * 0.87, r[3] }); } return v;
}
inline std::vector<Mode> sheet (double tone)
{
    std::vector<Mode> v; for (int m = 0; m < 7; ++m) for (int n = 0; n < 5; ++n) if (const double r = (m * m + 2.6 * n * n) / 4; m + n > 1 && r < 11) { const double f = tone * r * (1 + 0.013 * std::sin (7.0 * m + 3.0 * n)); v.push_back ({ m, n, f * 0.9994, f * 1.0006, 5.5 / std::sqrt (r), 5 / std::sqrt (r), 1 / (1 + 0.12 * r) }); } return v;
}
/** A gong or a cymbal: hundreds of close tones. For each octave, from recordings of real ones: how loud when struck hard and softly, how long it lasts, and how slowly it comes. */
struct Octave { double hertz, hard, soft, die, grow; };
inline std::vector<Mode> dish (std::vector<double> tones, const std::vector<Octave>& of, const std::vector<std::pair<double, int>>& more, uint32_t luck)
{
    Random q; q.s = luck; for (int i = 0; i < 9; ++i) q.even();
    for (auto& [from, many] : more) for (int i = 0; i < many; ++i) tones.push_back (from * std::pow (2.0, (i + 0.1 + 0.8 * q.even()) / many)); std::sort (tones.begin(), tones.end());
    const auto at = [&] (double f, double Octave::* what) { size_t i = 1; while (i + 1 < of.size() && of[i].hertz < f) ++i; const auto& a = of[i - 1]; const auto& b = of[i]; return mix (a.*what, b.*what, std::clamp (std::log (f / a.hertz) / std::log (b.hertz / a.hertz), 0.0, 1.0)); };
    std::vector<Mode> v; int k = 0; for (double f : tones)
    {
        double near = 0; for (double g : tones) near += std::abs (std::log2 (g / f)) < 0.5; const double loud = at (f, &Octave::hard), apart = f * (k == 0 ? 0.00002 : 0.0006 + 0.0024 * q.even()), die = at (f, &Octave::die) * (0.8 + 0.4 * q.even());
        v.push_back ({ k == 0 ? 0 : 1 + (k * 5) % 8, 0, f - apart, f + apart, die, die * 0.92, gain (loud) * (0.5 + 0.9 * q.even()) / std::sqrt (near), at (f, &Octave::grow), at (f, &Octave::soft) - loud }); ++k;
    }
    return v;
}
inline const Thing& thing (int i)
{
    static const Thing all[things] {
        // Measured. A shade of the green sort, struck once.
        { "Green shade", Shape::round, 433.3, 1500, 1, { { 2, 0, 144.44, 147.86, 11.9, 15.0, .0102 }, { 3, 0, 431.85, 434.75, 11.2, 10.5, .037 }, { 4, 0, 868.70, 871.77, 6.4, 5.0, .0206 }, { 5, 0, 1438.72, 1442.70, 3.7, 4.1, .0087 }, { 6, 0, 2127.0, 2133.9, 3.2, 2.2, .0034 }, { 7, 0, 2923.9, 2926.0, 1.46, .9, .0030 }, { 8, 0, 3784.1, 3786.9, .6, 1.07, .0042 }, { 3, 1, 1737.8, 1743.1, .54, 1.9, .0007 } } },
        // Measured. A white enamelled one, struck in many places.
        { "White shade", Shape::round, 765.1, 1500, 1, { { 2, 0, 133.6, 134.4, 8, 8, .004 }, { 3, 0, 413.6, 414.5, 6.5, 7.5, .0073 }, { 4, 0, 764.32, 765.84, 3.5, 4.3, .032 }, { 3, 1, 827.05, 829.91, 4.2, 3.3, .011 }, { 4, 1, 943.0, 944.2, 1.0, 3.0, .0036 }, { 5, 0, 1113.8, 1119.7, 3.2, 2.2, .036 }, { 4, 1, 1241.7, 1244.1, 1.3, 2.0, .0035 }, { 5, 1, 1378.2, 1382.8, 2.3, 2.6, .0255 }, { 6, 0, 1569.3, 1571.7, 3.1, 1.7, .007 }, { 5, 1, 1715.6, 1719.7, 2.5, 2.6, .0029 }, { 6, 1, 1840.5, 1843.1, 3.0, 2.4, .0048 }, { 7, 0, 1941.5, 1948.1, 1.8, 1.9, .0054 }, { 6, 1, 1968.2, 1973.8, 1.0, 1.1, .0074 }, { 7, 1, 2037.0, 2041.4, 2.2, 2.0, .0019 }, { 8, 0, 2119.8, 2125.2, 2.3, 1.6, .0016 }, { 7, 1, 2294.7, 2299.4, 1.2, .9, .0018 }, { 9, 0, 2834.0, 2838.1, 1.6, .9, .0043 }, { 8, 1, 2930.0, 2944.6, .29, .22, .014 }, { 9, 1, 3063.7, 3065.0, .8, .3, .0035 }, { 10, 0, 3926.2, 3932.8, .25, .45, .0037 } } },
        // From here on, the ratios of such shapes in textbooks, with decays and strengths by guesswork.
        { "Wine glass", Shape::round, 660, 3000, .35, series (660, .0035, { { 2, 1, 3.6, 1 }, { 3, 2.32, 2.4, .5 }, { 4, 4.25, 1.4, .33 }, { 5, 6.63, .8, .2 }, { 6, 9.38, .5, .12 }, { 7, 12.5, .3, .07 } }) },
        { "Milk bottle", Shape::round, 1480, 2500, 1.3, series (1480, .012, { { 0, .13, .22, .5 }, { 2, 1, .45, 1 }, { 3, 1.71, .36, .7 }, { 2, 2.24, .25, .4 }, { 4, 2.93, .24, .45 }, { 5, 4.35, .16, .3 }, { 6, 6.1, .1, .2 } }) },
        { "Bell", Shape::round, 330, 2500, .6, series (330, .0022, { { 2, .5, 14, .5 }, { 2, 1, 8, .55 }, { 3, 1.19, 7, .85 }, { 3, 1.5, 4, .3 }, { 4, 2, 5, 1 }, { 4, 2.51, 2, .3 }, { 5, 2.66, 2.5, .35 }, { 5, 3.01, 2, .5 }, { 6, 4.17, 1.5, .35 }, { 7, 5.43, 1, .22 }, { 8, 6.8, .7, .13 } }) },
        { "Brake drum", Shape::round, 560, 2000, 1.2, series (560, .006, { { 2, 1, 2.2, .8 }, { 3, 2.83, 1.7, 1 }, { 4, 5.42, 1.2, .7 }, { 5, 8.77, .8, .45 }, { 6, 12.87, .5, .3 }, { 7, 17.7, .3, .18 }, { 2, 3.6, .9, .4 } }) },
        { "Steel tube", Shape::tube, 220, 2000, .8, series (220, .004, { { 1, 1, 6, .5 }, { 2, 2.756, 6, 1 }, { 3, 5.404, 4, .8 }, { 4, 8.933, 2.6, .6 }, { 5, 13.345, 1.7, .4 }, { 6, 18.64, 1.1, .25 }, { 7, 24.8, .7, .15 } }) },
        { "Steel sheet", Shape::sheet, 170, 900, 1.2, sheet (170) },
        // Measured, both by octaves: tests/metals.py. The tones of the gong up to 900 are its own.
        { "Gong", Shape::dish, 143.6, 400, .5, dish ({ 143.6, 295, 313.5, 345, 395.5, 416, 424, 488, 567, 621, 877 }, { { 130, -9, -1.5, 48, 0 }, { 260, -9, -11, 18, .006 }, { 500, -4, -18, 17, .015 }, { 1000, -11, -46, 15, .10 }, { 2000, -11, -76, 10, .22 }, { 4000, -18, -110, 5.5, .35 }, { 8000, -38, -150, 4, .55 } }, { { 650, 14 }, { 1300, 26 }, { 2600, 34 }, { 5200, 30 } }, 1966) },
        { "Orchestral cymbal", Shape::dish, 459, 2500, .5, dish ({ 210, 262, 328, 347, 459, 494, 542, 563, 601, 654 }, { { 180, -21, -17, 16, .02 }, { 500, -7, -2, 14, .003 }, { 1000, -13, -16, 12, .01 }, { 2000, -10, -38, 9, .05 }, { 4000, -4, -54, 6.5, .09 }, { 8000, -4, -78, 4.6, .18 }, { 14000, -14, -110, 3.2, .25 } }, { { 700, 12 }, { 1400, 22 }, { 2800, 38 }, { 5600, 46 }, { 11200, 24 } }, 1967) } };
    return all[std::clamp (i, 0, things - 1)];
}
/** How much of a tone a beater wakes: a soft one leaves the high tones asleep. */
inline double woken (const Mode& k, double f, double hard, double cut) { return k.soft < 0 ? gain (k.soft * (1 - std::pow (std::clamp ((hard - 0.05) / 0.95, 0.0, 1.0), 0.4))) : 1 / (1 + (f / cut) * (f / cut)); }
/** How strongly one of a pair is set going by a blow here. 1 where it was measured: round 0, and edge 0.9. */
inline double struck (const Thing& t, const Mode& k, int which, double place, double edge)
{
    if (t.shape == Shape::tube) { const double x = std::min (place, 1 - place), p = (k.n + 0.5) * pi, g = std::abs (std::exp (-p * x) + std::cos (p * x) - std::sin (p * x)) / 2, side = edge * pi / 2; return (0.06 + 0.94 * g) * std::abs (which ? std::sin (side) : std::cos (side)) * 1.3 + 0.02; }
    if (t.shape == Shape::sheet) return 0.05 + 0.95 * std::abs (std::cos (k.n * pi * place) * std::cos (k.m * pi * edge));
    if (t.shape == Shape::dish) { const double turn = 2 * pi * k.n * place + pi / 4, g = std::abs (which ? std::sin (turn) : std::cos (turn)); return k.n == 0 ? 1.5 - 0.55 * edge : (0.4 + 0.6 * g) / 0.8243 * std::pow (std::max (0.05, edge) / 0.9, 0.16 * k.n); }
    // Round the rim each of a pair has its own still points. Towards the middle, modes with many waves die out first.
    const double turn = 2 * pi * k.n * place + pi / 4, g = std::abs (which ? std::sin (turn) : std::cos (turn)); return (0.12 + 0.88 * g) / 0.7422 * std::pow (std::max (0.05, edge) / 0.9, 0.5 * std::max (1, k.n));
}
}
