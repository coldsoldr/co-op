# Bubbler

*ESC_CODE's own Opus release of the Delay Trio's granular delay.*

ESC_CODE's own Opus release of Bubbler, the granular delay of his Delay Trio, as one .opmod or in the trio's zip with the illustrated manual. It is the same plugin as the Bubbler listing, which also carries op1r's port: overlapping grains with their own timing, size, pitch and direction, after Tom Erbe's SoundHack +bubbler.

## Controls

| Page | Blue | Green | White | Orange |
|---|---|---|---|---|
| Main | Time | Feedback | Density | Mix |
| Shift, page 2 | Time Var | Start Var | Size | Size Var |
| Shift, page 3 | Pitch | Pitch Var | Filter (press for Reso) | Reverse |

Hold shift and use left and right to move between pages 2 and 3; letting go of shift goes back to Main, and the last page is remembered. Pitch steps through −12, −7, −5, −3, off, key (follows MIDI notes), +3, +5, +7 and +12. Pitch Var is the chance a grain jumps by an octave. More feedback means more bubbles on the screen. The longest base delay is one second, and turning an encoder faster moves its value further.

## Who made it

Bubbler is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0-or-later). It ports Tom Erbe's +bubbler from SoundHack's Delay Trio, whose original code keeps its BSD-style licence. Built with LizardMan's Opus plugin kit.

## Get it

Bubbler 1.5.2 is one of the three Delay Trio effects, for Opus core 2.31 or later on the original OP-1 (firmware 246). Download `bubbler.opmod`, or all three with the illustrated manual, from the [device page](https://volkerjunginger.github.io/OP-1/delay-trio.html#bubbler). Copy the `.opmod` to the `mods` folder on the OP-1's disk (remove older copies first), eject and restart, then pick it from a synth or drum effect slot. It is an instrument effect: on the master it passes audio through and shows "instrument only". When upgrading from an earlier version, choose the effect again and save the sound. co-op lists it for reference and hosts no copy.

## Links

- [Delay Trio device page](https://volkerjunginger.github.io/OP-1/delay-trio.html): downloads, controls and credits
- [Illustrated manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/delay-trio.pdf): every control and the original algorithms
- [Install, source and notices](https://github.com/VolkerJunginger/OP-1/tree/main/Delay-Trio)
- [SoundHack](https://www.soundhack.com/)
