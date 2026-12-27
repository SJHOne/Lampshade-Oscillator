# Lampshade Oscillator VST3

Strike a lampshade, take away the strike, and rebuild it on twelve oscillators, as Delia Derbyshire did for *Blue Veils and Golden Sands*. No recordings are used: every sound is calculated.

![The green shade, still ringing](manual/images/window.jpg)

**[The manual (PDF)](manual/Lampshade%20Oscillator%20Manual.pdf)**

An early version. The plan is `IMPLEMENTATION_PLAN.md`.

- **Strike it:** click on it, or play it from a keyboard. Where it is struck changes the balance of its tones.
- **Ten things:** a green and a white enamel shade, a gong and an orchestral cymbal, all measured from real ones; and a wine glass, milk bottle, bell, brake drum, steel tube and steel sheet, worked out from their shapes. Four beaters, from felt to metal.
- **Take away the strike:** fade up into the ringing, or turn it over.
- **Twelve oscillators** take the twelve strongest tones. Fade them by hand, or let them drift.
- **Treatments:** ring modulator, filter, tape, echo and plate.
- **Eight cards** keep whole sounds in the song. **Drag as WAV** takes one strike to a folder or a track.

![The ten things to strike](manual/images/things.jpg)

What she did is told at [WikiDelia](https://wikidelia.net/wiki/Green_Lampshade) and in [Teresa Winter's thesis](https://etheses.whiterose.ac.uk/11590/).

## Code
- `dsp/` the strikes, oscillators and treatments, plain C++17, no JUCE · `plugin/` JUCE 9 plugin and window
- `art/` the Blender script for the window's pictures. Blender is needed only to change them: `blender -b --factory-startup -P art/bench.py -- build/art`, then `python art/pack.py build/art` (needs Pillow and numpy)
- `manual/` the manual: `python manual/build.py build/checks` makes the PDF from `manual.html` and the tests' pictures (needs Pillow, pypdf, and Chrome or Edge)
- `release/` `Make release.bat` builds, tests, packs and uploads a draft release; with `-NoUpload` it stops at the zip
- `trial/` the first sketches of the sound, in Python
- `tests/` engine, plugin and VST3 host tests

## Building
Visual Studio 2022 C++ tools with CMake. The first build downloads JUCE 9.0.7, unless `-DFETCHCONTENT_SOURCE_DIR_JUCE=` names a copy.

    cmake -S . -B build/full -G "Visual Studio 17 2022" -A x64
    cmake --build build/full --config Release --parallel
    sh tests/check.sh

The last needs pluginval in `tools/pluginval`, which is not in git. The plugin and a program that runs alone are in `build/full/LampshadeOscillator_artefacts/Release`.

## Licence
GNU AGPL, version 3: see `LICENSE` and `NOTICE`. An independent tribute, not made or endorsed by the BBC.
