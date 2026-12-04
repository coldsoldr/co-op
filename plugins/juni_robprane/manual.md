# Juni (HK)

*Hundekraft's Juno-style polysynth, as a native Opus 2 plugin.*

Juni is hundekraft's Juno-106-style synth: one oscillator per voice with saw, pulse and sub, into a four-pole filter and a chorus with three modes. This is robprane's port of it to Opus 2, with the original screen art.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Tone | Resonance |
| Green | Shape | High-pass |
| White | Sweep | PWM rate |
| Orange | Chorus | none |

Push blue, green or white for the page-2 view of its knob. Otherwise it plays like the original: see [JUNI in the hundekraft workshop](https://hundekraft.github.io/op1-workshop/).

## Who made it

Juni (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. JUNI is by hundekraft, from the [OP-1 workshop](https://github.com/Hundekraft/op1-workshop) (GPL-3.0-or-later). Its filter and chorus are voiced after FM-106 by PatttF, which builds on KR-106 (Ultramaster) by Karl LaRocca (GPL-3.0). The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Juni (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `juni.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.juni)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
