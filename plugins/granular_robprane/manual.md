# Granular (HK)

*A granular synth for sampler recordings, as a native Opus 2 plugin.*

Granular plays a sampler recording as clouds of grains, up to 24 at once, from the position you choose. It comes from pcppcp's op1r, by way of hundekraft's kennel port, and this is robprane's port of it to Opus 2: pick any sampler sample from shift and T1, or record one from the mic or line input.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Position | Pitch (-24 to +24 semitones) |
| Green | Density | Shape |
| White | Size | none |
| Orange | Chaos | Gain |

Push blue, green or orange for the page-2 view of its knob; push white for a tip on choosing the sample. Pick the sample with shift and T1, then granular. Otherwise it plays like the original: see [op1r](https://github.com/pcppcp/op1r).

## Who made it

Granular (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. Granular comes from pcppcp's [op1r](https://github.com/pcppcp/op1r), ported to kennel by hundekraft. robprane's NOTICE credits the engine to pcppcp, displayname808 and hundekraft (GPL-3.0-or-later). The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Granular (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `granular.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.granular)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
