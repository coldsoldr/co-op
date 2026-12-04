# TWIST

*Five LFOs that morph towards random and fold.*

Five LFOs that morph from regular waves towards smooth random. RAND and FOLD act more on each lane from A to E, so A keeps its shape while E goes fully random or folded, and an internal sine or one of the lanes can move both. Each lane has its own wave, depth and targets.

## Controls

Choose TWIST in the LFO slot of Synth or Drum with shift + T4, and turn it on.

| Encoder | Turn | Push |
|---|---|---|
| Blue | The period in ms, or a tempo division | MS / SYNC |
| Green | RAND, or its MOD depth | RND / MOD |
| White | FOLD, or its MOD depth | FOLD / MOD |
| Orange | The internal sine's period, or lane A–E as the source | MS / LFO |

All five lanes share one clock and start as sine waves. A keeps its base shape; B, C and D get 25%, 50% and 75% of RAND, and E all of it, so at full RAND and no FOLD, E is smooth random. FOLD reflects the peaks of the morphed wave in the same steps from B to E. Try FOLD with RAND at zero first, then add RAND. To move them with the MOD source, leave RAND or FOLD somewhere between 0% and 100% so they have room both ways.

**Lanes A to E:** hold shift and turn any encoder to step through the overview and the five lanes. On a lane page, blue sets its waveform (its period follows the overview's clock), green its depth, white its instrument or envelope target (push to switch INST / ENV) and orange a separate effect target. OFF turns a route off; N/A marks a target that isn't there. In INST mode the targets are the instrument's blue, green, white and orange controls; in ENV mode the envelope's attack, decay, sustain and release.

## Who made it

TWIST is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Built with LizardMan's Opus plugin kit. It takes TILT's five-lane structure into random morphing and wavefolding.

## Get it

TWIST 1.0.1 is one of the four one to many devices, in one zip with the manual on the [device page](https://volkerjunginger.github.io/OP-1/one-to-many.html#twist), for Opus core 2.31 or later on the original OP-1 (firmware 246). Delete older copies from the `mods` folder on the OP-1's disk and restart, then copy the `.opmod` files to `mods` in disk mode, eject, restart and enable them in Opus. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/one-to-many.html): download, every device and credits
- [Manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/One-To-Many-1.0-Manual-EN.pdf): controls and patch recipes
- [Install and source](https://github.com/VolkerJunginger/OP-1/tree/main/One-To-Many)
