# Delayed

*A modulated delay with a resonant filter and Freeze, from SoundHack's +delay.*

A modulated delay from ESC_CODE's Delay Trio. An LFO with six shapes moves the read position for chorus, flanging and drifting pitch, a resonant filter shapes repeats that feed back up to 200%, and Freeze holds what is in the buffer. A port of Tom Erbe's SoundHack +delay, on Opus and on op1r.

## Controls

| Page | Blue | Green | White | Orange |
|---|---|---|---|---|
| Main | Time | Feedback | Filter (press for Reso) | Mix (press for Freeze) |
| Shift | LFO Freq | LFO Depth | LFO Shape | LFO Phase |

The LFO shapes are sine, triangle, square, up, down and random. Smooth LFO, in the plugin's Opus settings, softens abrupt changes, including both edges of the square. While frozen, the running girl and clock on the screen turn white. The longest base delay is one second, and turning an encoder faster moves its value further.

op1r's port has the same layout: press white for Reso and orange for Freeze, shift and turn for the LFO, and shift and press for the Smooth LFO layer.

## Who made it

Delayed is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0-or-later). It ports Tom Erbe's +delay from SoundHack's Delay Trio, whose original code keeps its BSD-style licence. Built with LizardMan's Opus plugin kit. The op1r build is pcppcp's port of it.

## Get it

On Opus, Delayed 1.0.1 is one of the three Delay Trio effects, for Opus core 2.31 or later on the original OP-1 (firmware 246): download its `.opmod`, or all three with the illustrated manual, from the [device page](https://volkerjunginger.github.io/OP-1/delay-trio.html#delayed). Copy the `.opmod` to the `mods` folder on the OP-1's disk (remove older copies first), eject and restart, then pick it from a synth or drum effect slot. It is an instrument effect: on the master it passes audio through and shows "instrument only". When upgrading from an earlier version, choose the effect again and save the sound.

On op1r 78 it is the plugin file `delayed.op1p`: tick it in [op1r's web patcher](https://pcppcp.github.io/op1r/web/) (Connect OP-1 installs it over USB), or download it here with op1r chosen in Settings.

co-op lists it for reference and hosts no copy.

## Links

- [Delay Trio device page](https://volkerjunginger.github.io/OP-1/delay-trio.html): downloads, controls and credits
- [Illustrated manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/delay-trio.pdf): every control and the original algorithms
- [Install, source and notices](https://github.com/VolkerJunginger/OP-1/tree/main/Delay-Trio)
- [SoundHack](https://www.soundhack.com/)
- [op1r](https://github.com/pcppcp/op1r)
