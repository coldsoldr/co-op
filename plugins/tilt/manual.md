# TILT

*Five LFOs spread in rate and phase.*

Five LFOs spread in rate and phase around the centre lane C. TILT sets the rate ratios, from all equal to a quarter up to four times C's rate, ROT shifts their phases, and C runs free in milliseconds or in tempo. Each lane has its own wave, depth and targets.

## Controls

Choose TILT in the LFO slot of Synth or Drum with shift + T4, and turn it on.

| Encoder | Turn | Push |
|---|---|---|
| Blue | C's period in ms, or its tempo division | MS / SYNC |
| Green | TILT, or its MOD depth | TILT / MOD |
| White | ROT, or its MOD depth | ROT / MOD |
| Orange | The internal sine's period, or lane A–E as the source | MS / LFO |

At zero TILT all five lanes run at C's rate; at +100% A to E run at ¼, ½, 1, 2 and 4 times it, and negative TILT reverses the order. ROT moves their relative phase and leaves the rates alone. C starts at a 1,000 ms period; in SYNC it follows the Opus tempo, and the other lanes keep their ratios, so they can fall between standard divisions. One modulation source can move both TILT and ROT, with a depth for each, and the depth scales to the travel left in each direction.

**Lanes A to E:** hold shift and turn any encoder to step through the overview and the five lanes. On a lane page, blue sets its waveform (its period follows the overview's clock), green its depth, white its instrument or envelope target (push to switch INST / ENV) and orange a separate effect target. OFF turns a route off; N/A marks a target that isn't there. In INST mode the targets are the instrument's blue, green, white and orange controls; in ENV mode the envelope's attack, decay, sustain and release.

## Who made it

TILT is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Built with LizardMan's Opus plugin kit.

## Get it

TILT 1.0.1 is one of the four one to many devices, in one zip with the manual on the [device page](https://volkerjunginger.github.io/OP-1/one-to-many.html#tilt), for Opus core 2.31 or later on the original OP-1 (firmware 246). Delete older copies from the `mods` folder on the OP-1's disk and restart, then copy the `.opmod` files to `mods` in disk mode, eject, restart and enable them in Opus. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/one-to-many.html): download, every device and credits
- [Manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/One-To-Many-1.0-Manual-EN.pdf): controls and patch recipes
- [Install and source](https://github.com/VolkerJunginger/OP-1/tree/main/One-To-Many)
