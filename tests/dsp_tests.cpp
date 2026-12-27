// The engine's promises, measured.
#include "Engine.h"
#include <chrono>
#include <cstdio>
#include <functional>
#include <string>
using namespace lamp;
using Sound = std::vector<double>;
static int failures = 0;
static void check (bool ok, const char* what, double v = 0) { std::printf ("%s  %s: %.4g\n", ok ? "ok  " : "FAIL", what, v); failures += ! ok; }
static double dB (double x) { return 20 * std::log10 (x + 1e-12); }
static double rms (const Sound& y, double from, double to, double rate = 48000) { double t = 0; const auto a = (size_t) (from * rate), b = std::min (y.size(), (size_t) (to * rate)); for (size_t i = a; i < b; ++i) t += y[i] * y[i]; return std::sqrt (t / (double) (b - a)); }
static double peak (const Sound& y) { double m = 0; for (double v : y) m = std::max (m, std::abs (v)); return m; }
static double at (const Sound& y, double hz, double from, double to, double rate = 48000)
{
    double c = 0, s = 0, n = 0; const auto a = (size_t) (from * rate), b = (size_t) (to * rate); for (size_t i = a; i < b; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * pi * (double) (i - a) / (double) (b - a)); c += w * y[i] * std::cos (2 * pi * hz * (double) i / rate); s += w * y[i] * std::sin (2 * pi * hz * (double) i / rate); n += w; }
    return 2 * std::sqrt (c * c + s * s) / n;
}
static Sound run (double seconds, const Settings& s, const std::function<void (Engine&, double)>& hands, double rate = 48000, Sound* other = nullptr)
{
    Engine e; e.prepare (rate); Sound y; const int n = (int) (seconds * rate), every = (int) (rate / 100); for (int i = 0; i < n; ++i) { if (i % every == 0) hands (e, i / every * 0.01); const auto p = e.next (s); y.push_back ((p.left + p.right) / 2); if (other != nullptr) other->push_back (p.left - p.right); } return y;
}
static bool now (double t, double when) { return std::abs (t - when) < 0.001; }
static std::function<void (Engine&, double)> once (double note, const Settings& s, double hard = 0.8, double for_ = 0) { return [=] (Engine& e, double t) { if (now (t, 0)) e.on (note, hard, s, for_); }; }
int main()
{
    _mm_setcsr (_mm_getcsr() | 0x8040); const Settings dry;
    check (peak (run (0.5, dry, [] (Engine&, double) {})) == 0, "silent until struck");
    for (int k = 0; k < things; ++k)
    {
        double least = 9, most = 0; for (double h : { 0.05, 0.35, 0.65, 1.0 }) for (double place : { 0.0, 0.21, 0.5 }) for (double note : { own, 45.0, 81.0 }) { Settings s; s.strike.kind = k; s.strike.hard = h; s.strike.place = place; const auto y = run (0.7, s, once (note, s)); least = std::min (least, peak (y)); most = std::max (most, peak (y)); }
        std::printf ("%s, %d partials\n", thing (k).name, 2 * (int) thing (k).modes.size()); check (least > 0.12 && most < 0.95, "every beater, place and key is loud enough and not too loud, most", most); std::printf ("      least %.2f\n", least);
        Settings s; s.strike.kind = k; const auto q = twelve (s.strike); check (q[0].hertz > 20 && q[11].hertz > q[0].hertz, "has twelve partials to rebuild it, up to c/s", q[11].hertz);
    }
    {   // The green shade against the recording's measurements: beats, slow decay, and the strengths of its pairs.
        const auto y = run (9, dry, once (own, dry)); const double real[][3] { { 144.44, 147.86, -8.6 }, { 431.85, 434.75, 0 }, { 868.70, 871.77, -14.8 }, { 1438.72, 1442.70, -27.1 } }; const auto louder = [&] (const double* r) { return std::max (at (y, r[0], 1, 3), at (y, r[1], 1, 3)); };      // measured in the same way
        double off = 0; for (auto& r : real) off = std::max (off, std::abs (dB (louder (r) / louder (real[1])) - r[2])); check (off < 4, "the strongest pairs are as strong as measured after two seconds, worst dB apart", off);
        check (std::abs (dB (rms (y, 7, 8) / rms (y, 1, 2)) + 33) < 5, "it falls as the recording does in six seconds, about 33 dB", dB (rms (y, 7, 8) / rms (y, 1, 2)));
        double lo = 9, hi = 0; for (double t = 1; t < 1.7; t += 0.02) { const double v = rms (y, t, t + 0.03); lo = std::min (lo, v); hi = std::max (hi, v); } check (dB (hi / lo) > 6, "and it shimmers, dB", dB (hi / lo));
        Settings s; s.strike.shimmer = 0; const auto z = run (3, s, once (own, s)); lo = 9; hi = 0; for (double t = 1; t < 1.7; t += 0.02) { const double v = rms (z, t, t + 0.03); lo = std::min (lo, v); hi = std::max (hi, v); } check (dB (hi / lo) < 4, "until Shimmer is turned down", dB (hi / lo));
        const auto t = twelve (dry.strike); check (std::abs (t[0].hertz - 144.44) < 0.1 && std::abs (t[11].hertz - 2926) < 0.1, "its twelve strongest are its six lowest pairs", t[11].hertz);
    }
    {   // The gong and the cymbal: high tones that come late, and more of them for a hard blow.
        const auto high = [&] (const Sound& y, double from, double to, double lo, double hi) { double v = 0; for (double f = lo; f < hi; f *= 1.003) v += std::pow (at (y, f, from, to), 2); return std::sqrt (v); };
        for (int k : { 8, 9 }) { Settings s; s.strike.kind = k; s.strike.hard = .35; const double lo = k == 8 ? 1500 : 6000, hi = 2 * lo; const auto y = run (1.6, s, once (own, s)), hard = run (1.6, s, once (own, s, 1)), soft = run (1.6, s, once (own, s, .4)); const std::string n = thing (k).name;
            const auto share = [&] (const Sound& z) { return dB (high (z, .3, .5, lo, hi) / rms (z, .3, .5)); }; check (share (hard) > share (soft) + 12, (n + ": a hard blow wakes the high tones, dB more").c_str(), share (hard) - share (soft));
            check (high (y, .3, .4, lo, hi) / rms (y, .3, .4) > 1.1 * high (y, 0, .1, lo, hi) / rms (y, 0, .1), (n + ": they swell after the blow, times").c_str(), high (y, .3, .4, lo, hi) / rms (y, .3, .4) / (high (y, 0, .1, lo, hi) / rms (y, 0, .1))); }
        Settings s; s.strike.kind = 8; const auto g = run (12, s, once (own, s)); check (at (g, 143.6, 9, 12) > .2 * at (g, 143.6, .5, 3.5), "the gong's deepest tone is still there after ten seconds, dB", dB (at (g, 143.6, 9, 12) / at (g, 143.6, .5, 3.5)));
    }
    {   // Keys are in tune, both ways. Slowed tape lasts longer.
        for (bool tape : { true, false }) { Settings s; s.strike.tape = tape; const auto y = run (2, s, once (57, s)); check (at (y, 220 * 434.75 / 433.3, 0.2, 1.8) > 0.05 && at (y, 233, 0.2, 1.8) < 0.01, tape ? "a key plays it in tune, copied on tape" : "and struck afresh"); }
        const auto life = [&] (bool tape, double n) { Settings s; s.strike.tape = tape; const auto y = run (5, s, once (n, s)); return dB (rms (y, 1, 2) / rms (y, 4, 5)); }; check (life (true, 81) > 2.5 * life (true, 57) && std::abs (life (false, 81) - life (false, 57)) < 8, "a faster copy dies sooner, dB", life (true, 81) - life (true, 57));
    }
    {   // Beaters, and where.
        const auto top = [&] (double h) { Settings s; s.strike.hard = h; const auto y = run (0.5, s, once (own, s)); return dB (at (y, 2923.9, 0, 0.4) / at (y, 433.3, 0, 0.4)); }; check (top (1) > top (0.05) + 12, "metal is brighter than felt, dB", top (1) - top (0.05));
        const auto two = [&] (double p) { Settings s; s.strike.place = p; const auto y = run (6, s, once (own, s)); return dB (at (y, 431.85, 1, 5) / at (y, 434.75, 1, 5)); }; check (std::abs (two (1 / 24.0) - two (3 / 24.0)) > 12, "round the rim, the balance within a pair changes, dB", two (1 / 24.0) - two (3 / 24.0));
    }
    {   // Without the strike; turned over; the blade.
        Settings s; s.strike.cut = 0.2; s.strike.rise = 1; const auto y = run (3, s, once (own, s)); check (rms (y, 0, 0.1) < 0.05 * rms (y, 1, 1.4), "without the strike it fades up, dB", dB (rms (y, 0, 0.1) / rms (y, 1, 1.4)));
        s = {}; s.over = true; s.chop = 2; const auto b = run (3, s, once (own, s)); check (rms (b, 1.7, 1.99) > 2 * rms (b, 0.01, 0.4) && rms (b, 2.02, 3) < 1e-5, "turned over it swells and stops dead", rms (b, 2.02, 3)); s.over = false; const auto f = run (3, s, once (own, s)); check (rms (f, 1.5, 1.9) > 0.01 && rms (f, 2.02, 3) < 1e-6, "chop cuts it short");
        s = {}; s.cutAtRelease = true; const auto off = [&] (Engine& e, double t) { if (now (t, 0)) e.on (69, 0.8, s); if (now (t, 0.5)) e.off (69, s); }; check (rms (run (1, s, off), 0.52, 1) < 1e-6, "letting go can cut it"); s.cutAtRelease = false; check (rms (run (1, s, off), 0.52, 1) > 0.02, "or leave it to ring");
    }
    {   // The twelve oscillators.
        Settings s; s.struck = 0; s.rebuilt = 1; s.bank.rise = 0.5; s.bank.fall = 0.5; const auto y = run (6, s, [&] (Engine& e, double t) { if (now (t, 0)) e.on (69, 0.8, s); if (now (t, 4)) e.off (69, s); });
        check (rms (y, 0, 0.1) < 0.1 * rms (y, 1, 2) && std::abs (dB (rms (y, 3, 4) / rms (y, 1, 2))) < 1, "they rise and stay while a key is held, dB", dB (rms (y, 3, 4) / rms (y, 1, 2))); check (rms (y, 4.6, 6) < 1e-6, "and fade when it is let go");
        const auto only = [&] (int i) { Settings q = s; q.bank.level.fill (0); q.bank.level[(size_t) i] = 1; return run (4, q, once (own, q)); }; const auto t = twelve (s.strike); double worst = 1; for (int i = 0; i < 12; ++i) { const auto z = only (i); worst = std::min (worst, at (z, t[(size_t) i].hertz, 1, 4) / (1.4142 * rms (z, 1, 4))); } check (worst > 0.98, "each level works one pure tone", worst);
        s.drift = 1; const auto w = run (20, s, once (own, s)); double lo = 9, hi = 0; for (int i = 2; i < 19; ++i) { const double v = rms (w, i, i + 1); lo = std::min (lo, v); hi = std::max (hi, v); } check (dB (hi / lo) > 2 && peak (w) < 0.95, "drift moves them, dB", dB (hi / lo));
        for (int v : { 0, 1, 2 }) { Settings q; q.struck = 0; q.rebuilt = 1; q.bank.wave = v; q.bank.rise = 0.01; q.bank.level.fill (0); q.bank.level[5] = 1; const auto z = run (1, q, once (105, q)); const double f = t[5].hertz * hertz (105) / 433.3, all = 1.4142 * rms (z, 0.2, 1); double known = 0; for (int k = 1; k <= 15; k += 2) if (f * k < 24000) known += std::pow (at (z, f * k, 0.2, 1), 2); check (std::sqrt (known) > 0.99 * all, "no false tones at the top of the keyboard", std::sqrt (known) / all); }
    }
    {   // Ring modulator, filter, echo, plate, and all at once.
        Settings s; s.ring.on = true; s.ring.follow = false; const auto y = run (2, s, once (own, s)), p = run (2, dry, once (own, dry)); check (at (y, 434.75 + 187, 0.2, 1.8) > 10 * at (p, 434.75 + 187, 0.2, 1.8), "the ring modulator adds sums and differences");
        s = {}; s.filter.on = true; s.filter.low = 700; const auto z = run (1, s, once (own, s)); check (at (z, 433.3, 0, 1) < 0.5 * at (p, 433.3, 0, 1), "the filter takes the bottom out"); s = {}; s.echo = 0.5; s.echoTime = 0.4; s.chop = 0.1; const auto e = run (1, s, once (own, s)); check (rms (e, 0.4, 0.5) > 0.01 && rms (e, 0.2, 0.38) < 1e-4, "the echo comes when it should", rms (e, 0.4, 0.5));
        s = {}; s.plate = 0.5; s.chop = 0.1; double t3, t8; s.plateTime = 3; { const auto a = run (4, s, once (own, s)); t3 = dB (rms (a, 0.5, 1) / rms (a, 2.5, 3)); } s.plateTime = 8; { const auto a = run (4, s, once (own, s)); t8 = dB (rms (a, 0.5, 1) / rms (a, 2.5, 3)); } check (std::abs (t3 - 40) < 10 && std::abs (t8 - 15) < 6, "the plate lasts as long as it says, dB in two seconds of three", t3);
        s.again = 0.9; s.echo = 1; s.drive = 1; s.rebuilt = 1; s.plate = 1; s.chop = 0; const auto l = run (6, s, [&] (Engine& g, double t) { if (std::abs (t * 5 - std::round (t * 5)) < 0.001) g.on (50 + (int) (t * 5) % 12, 1, s); }); check (peak (l) <= 1, "everything at once stays within bounds, peak", peak (l));
        Sound d; run (1, dry, once (own, dry), 48000, &d); check (peak (d) > 0.02, "the two sides differ", peak (d));
    }
    {   // Rates and repeats.
        Settings s; s.drive = 0.5; s.rebuilt = 1; s.drift = 1; const auto a = run (1, s, once (69, s)), b = run (1, s, once (69, s)); check (a == b, "two goes are identical"); const auto c = run (1, s, once (69, s), 96000), d = run (1, s, once (69, s), 44100); check (std::abs (dB (rms (c, 0, 1, 96000) / rms (a, 0, 1))) < 0.7 && std::abs (dB (rms (d, 0, 1, 44100) / rms (a, 0, 1))) < 0.7, "44.1, 48 and 96 kHz agree, dB", dB (rms (c, 0, 1, 96000) / rms (a, 0, 1)));
        s = {}; s.vary = 1; s.chop = 0.9; const auto v = run (2, s, [&] (Engine& e, double t) { if (now (t, 0) || now (t, 1)) e.on (69, 0.8, s); }); check (Sound (v.begin(), v.begin() + 48000) != Sound (v.begin() + 48000, v.end()), "Vary makes each strike differ");
        Engine e; e.prepare (48000); e.on (28, 0.8, dry, 1); int n = 0; for (; n < 48000 * 400 && e.sounding(); ++n) e.next (dry); check (n < 48000 * 400, "a low strike left alone comes to an end, seconds", n / 48000.0);
    }
    {   // Cost: twelve notes with everything on.
        Engine e; e.prepare (48000); Settings s; s.strike.kind = 1; s.drive = s.wobble = s.echo = s.plate = 0.5; s.rebuilt = s.drift = 1; s.ring.on = s.filter.on = true; for (int i = 0; i < 12; ++i) e.on (50 + 3 * i, 1, s); const auto t0 = std::chrono::steady_clock::now(); double sum = 0; for (int i = 0; i < 96000; ++i) { s.bend = 1 + 1e-5 * (i % 1000); sum += e.next (s).left; } const double t = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count() / 2; check (t < 0.25 && std::isfinite (sum), "share of one processor core for twelve notes", t);
        { Engine c; c.prepare (48000); Settings q; q.strike.kind = 9; q.plate = .5; for (int i = 0; i < 12; ++i) c.on (50 + 3 * i, 1, q); const auto t1 = std::chrono::steady_clock::now(); double all = 0; for (int i = 0; i < 96000; ++i) { q.bend = 1 + 1e-5 * (i % 1000); all += c.next (q).left; } const double u = std::chrono::duration<double> (std::chrono::steady_clock::now() - t1).count() / 2; check (u < .35 && std::isfinite (all), "and for twelve cymbals", u); }
    }
    std::printf ("\n%d failure(s)\n", failures); return failures != 0;
}
