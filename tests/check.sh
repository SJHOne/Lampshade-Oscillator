#!/bin/sh
# Runs every check at once, from the project folder, after a build. Results go to build/checks.
L=build/checks; mkdir -p $L; V="$(pwd -W)/build/full/LampshadeOscillator_artefacts/Release/VST3/Lampshade Oscillator.vst3"; T=build/full/plugin_tests_artefacts/Release/plugin_tests.exe
r() { n=$1; shift; "$@" > "$L/$n.txt" 2>&1; echo "$n: exit $?"; }
r dsp build/full/Release/dsp_tests.exe & r plugin $T & r host build/full/host_test_artefacts/Release/host_test.exe "$V" & r pluginval tools/pluginval/pluginval.exe --strictness-level 10 --validate "$V" &
r picture $T picture $L/ui.png 1 thing0 & r picture_large $T picture $L/window.png 2 thing0 & r picture_small $T picture $L/small.png 0.667 still & r picture_about $T picture $L/about.png 1 about & for k in 1 2 3 4 5 6 7 8 9; do r picture_$k $T picture $L/thing$k.png 1 thing$k & done; wait
grep -h FAIL $L/*.txt; tail -n 1 $L/pluginval.txt
