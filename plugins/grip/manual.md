# GRIP

*A compressor with a HITS kick sidechain.*

A compressor for synth, drum or master effects, with RMS detection and a program-dependent response after the dbx 160A. Blend the compressed sound back in with Mix, or, on a drum effect, duck it under the HITS kick.

## Controls

Choose GRIP in a synth, drum or master effect slot.

| | Blue | Green | White | Orange |
|---|---|---|---|---|
| Turn | Threshold | Ratio | Attack | Release |
| Shift + turn | Knee | Range | Makeup | Mix |
| Press | | | Kick SC | Hold |

Kick SC, the HITS kick sidechain, works on a drum effect with HITS as the drum engine; the switch is shared for the session and starts off. Hold toggles FLUKE's hold on a drum or master effect when HITS is installed and FLUKE drives Drum. On a synth effect both are hidden. Turning an encoder faster moves its value further, so long sweeps take fewer turns.

## Who made it

GRIP is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Its RMS detection and gain response draw on the dbx 160A. Built with LizardMan's Opus plugin kit.

## Get it

FLUKE 2.0.4, HITS 1.0.4, FLUX 1.0.5 and GRIP 1.0.4 come as a set from the [device page](https://volkerjunginger.github.io/OP-1/fluke.html), each in its own zip or all four in one with the illustrated manual, for Opus core 2.57 or later on the original OP-1 (firmware 246). Back up, delete the older copies (and an old `hitsfluke.opmod`) from the `mods` folder on the OP-1's disk, eject and restart; then copy the new `.opmod` files to `mods`, eject and restart again. Update HITS and FLUX together. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/fluke.html#grip): downloads, every device and credits
- [Install, credits and source](https://github.com/VolkerJunginger/OP-1/tree/main/Fluke)
- [Illustrated manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/FLUKE%20v.2.0.0%20Manual.pdf)
