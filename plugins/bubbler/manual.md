# Bubbler

*A granular delay, from SoundHack's +bubbler.*

A granular delay from ESC_CODE's Delay Trio: the input is cut into overlapping grains that repeat with their own timing, size, pitch and direction. Density sets how many overlap, a resonant filter colours them, and Pitch can follow the notes you play. A port of Tom Erbe's SoundHack +bubbler, on Opus and on op1r.

## Controls

On Opus:

| Page | Blue | Green | White | Orange |
|---|---|---|---|---|
| Main | Time | Feedback | Density | Mix |
| Shift, page 2 | Time Var | Start Var | Size | Size Var |
| Shift, page 3 | Pitch | Pitch Var | Filter (press for Reso) | Reverse |

Hold shift and use left and right to move between pages 2 and 3; letting go of shift goes back to Main, and the last page is remembered. Pitch steps through −12, −7, −5, −3, off, key (follows MIDI notes), +3, +5, +7 and +12. Pitch Var is the chance a grain jumps by an octave. More feedback means more bubbles on the screen. The longest base delay is one second, and turning an encoder faster moves its value further.

op1r's port lays the controls out its own way, with up to eight grains: press blue for Size, green for Pitch (−12 to +12, or key for the last note played) and white for the filter; shift and turn for spread, jitter, size variation and reverse chance.

## Who made it

Bubbler is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0-or-later). It ports Tom Erbe's +bubbler from SoundHack's Delay Trio, whose original code keeps its BSD-style licence. Built with LizardMan's Opus plugin kit. The op1r build is pcppcp's port of it.

## Get it

On Opus, Bubbler 1.5.2 is one of the three Delay Trio effects, for Opus core 2.31 or later on the original OP-1 (firmware 246): download its `.opmod`, or all three with the illustrated manual, from the [device page](https://volkerjunginger.github.io/OP-1/delay-trio.html#bubbler). Copy the `.opmod` to the `mods` folder on the OP-1's disk (remove older copies first), eject and restart, then pick it from a synth or drum effect slot. It is an instrument effect: on the master it passes audio through and shows "instrument only". When upgrading from an earlier version, choose the effect again and save the sound.

On op1r 78 it is the plugin file `bubbler.op1p`: tick it in [op1r's web patcher](https://pcppcp.github.io/op1r/web/) (Connect OP-1 installs it over USB), or download it here with op1r chosen in Settings.

co-op lists it for reference and hosts no copy.

## Links

- [Delay Trio device page](https://volkerjunginger.github.io/OP-1/delay-trio.html): downloads, controls and credits
- [Illustrated manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/delay-trio.pdf): every control and the original algorithms
- [Install, source and notices](https://github.com/VolkerJunginger/OP-1/tree/main/Delay-Trio)
- [SoundHack](https://www.soundhack.com/)
- [op1r](https://github.com/pcppcp/op1r)
