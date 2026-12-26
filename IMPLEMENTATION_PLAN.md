# Lampshade Oscillator (VST3)

**Status:** 0.1.0 built, 2026-12-26: engine, plugin, rendered window, manual, Help and About. Stephen liked all the trials and asked for a range of things to strike, with selectors. Waiting to be tried in Cubase. Follows on from `E:\Claude\Ideas\struck-metal-vst3.md`.

After the green lampshade that Delia Derbyshire struck, took apart and rebuilt on twelve oscillators for *Blue Veils and Golden Sands*.

## What she said she did [1][2]
1. Hit the lampshade and recorded it.
2. Faded it up into the ring, without the start of the strike.
3. Found all its partials, and took the 12 strongest.
4. Rebuilt the sound on the Workshop's twelve oscillators, "to give a whooshing sound".

The high, reedy sound in the same piece was something else: square waves from valve oscillators, through every filter she could find to take out the low frequencies [2]. The melody was one note of her voice at different tape speeds [2].

## What the two recordings show
**Coolicon, 13 s, one strike and a light second knock 0.4 s later.** Its modes come in close pairs. Once the second knock is past, two modes in a band leave about a tenth unexplained.

| Pair, c/s | Beats | Time to fade by 60 dB |
|---|---|---|
| 144.4 and 147.9 | 3.4 a second | 12 to 15 s |
| 431.9 and 434.8 | 2.9 a second | 11 s |
| 868.7 and 871.8 | 3.1 a second | 5 to 6 s |
| 1438.7 and 1442.7 | 4.0 a second | 4 s |
| 2127.0 and 2133.9 | 6.9 a second | 2 to 3 s |
| 2923.9 and 2926.0 | 2.1 a second | 1 s |
| 3784.1 and 3786.9 | 2.8 a second | 1 s |

- **Why pairs:** a perfectly round shade would have one frequency for each. A real one is slightly out of round, which splits it in two. The beating is the shimmer.
- The first six pairs make twelve partials. That fits her twelve oscillators neatly, but it is our recording and not hers, so it proves nothing.
- The ratios are about 1 : 3 : 6 : 9.9 : 14.6 : 20 : 26, so it is not a harmonic sound, and has no single true pitch.

**INVAMEX, 37 s, over twenty strikes in different places.** Noisy, but useful: the frequencies stay the same while their levels change from strike to strike. About 20 pairs were found, crowded between 760 and 2300 c/s, so it clangs where the Coolicon sings. Weaker ones are less certain. The strike at 27.3 s has other frequencies, so it was perhaps held or hung differently.

The recordings are for measuring only. They are never put in the plugin or its repository.

## The plugin
An instrument. Three stages, left to right, which are her own steps.

1. **Strike.** A shade seen from the front. Click where to hit it: round the rim changes the balance within each pair, and so the shimmer; nearer the neck gives more of the high modes (a guess, not measured). Drag speed or key velocity is how hard. Beaters from felt to metal. Two shades, green and white; size, and how far out of round.
2. **Take away the strike.** Cut, rise, and turn over.
3. **Twelve oscillators.** The twelve strongest partials on twelve dials, each with its frequency, level and on/off. *Analyse* sets them from the shade as struck. Each can be faded by hand, or drift up and down by itself: the whoosh.

**Shared from Sting Machine and Plucked Sound:** tape-copied or retuned notes, echo and plate, eight stores, drag as WAV, presets, Help, About, look, tests and release script.

**Look:** the bench with a rendered enamel shade hanging on its flex, and the twelve oscillator dials below. Our own model of a shade. No maker's name on it.

## Order of work
1. Stephen listens to the trials and chooses.
2. Engine in plain C++, tested against the measured table.
3. Plugin with a plain window; try it in Cubase.
4. Rendered window.
5. Manual, Help, About in tribute to Delia Derbyshire, with the sources.
6. Recordings moved to `E:\Claude\Lampshade Oscillator Sources` before the first commit.

## Decided
- Eight things to strike: the two measured shades, and a wine glass, milk bottle, bell, brake drum, steel tube and steel sheet from textbook ratios, with guessed decays.
- No reedy square-wave sound: she made that by other means. It is a separate idea now, `E:\Claude\Ideas\filtered-reed-vst3.md`.
- The oscillators take the six pairs that are loudest a quarter of a second in. For the green shade these are its six lowest.
- The levels are relative to the strike, so they need no Analyse button: the middle is as found.
- Mouse strikes sound at the thing's own pitch. Keys tune its strongest tone.

## Sources
1. Brian Hodgson's Guardian obituary, quoted at https://wikidelia.net/wiki/Green_Lampshade
2. https://wikidelia.net/wiki/Blue_Veils_and_Golden_Sands
3. Teresa Winter, PhD thesis, University of York, 2015, p. 88 of the PDF: https://etheses.whiterose.ac.uk/11590/1/TeresaWinterThesis.pdf
