# Pinboard (HK)

*Hundekraft's VCS3-style pin-matrix synth, as a native Opus 2 plugin.*

Pinboard is hundekraft's synth built around a pin board, after the EMS VCS3: oscillators, noise and a ring modulator into a diode-ladder filter, patched on an 8 by 8 grid. This is robprane's port of it to Opus 2, with 64 patches, a pin editor on the screen and the trapezoid envelope on T2.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Shape | Osc 2 tune (8 steps) |
| Green | Frequency | Noise |
| White | Response | Ring |
| Orange | Patch (64 and custom) | Osc 3 rate |

Push orange to open the 8 by 8 pin editor: blue picks the row, green the column, white the pin (off, full, gentle or invert). On T2 the four knobs are the trapezoid envelope: attack, on, decay and off (manual). Tilting the OP-1 moves X and Y. Otherwise it plays like the original: see [PINBOARD in the hundekraft workshop](https://hundekraft.github.io/op1-workshop/).

## Who made it

Pinboard (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. PINBOARD is by hundekraft, from the [OP-1 workshop](https://github.com/Hundekraft/op1-workshop) (GPL-3.0-or-later). The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Pinboard (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `pinboard.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.pinboard)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
