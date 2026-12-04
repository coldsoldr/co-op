# Strum (HK)

*Hundekraft's strumming acoustic guitar, as a native Opus 2 plugin.*

Strum is hundekraft's Martin HD28 acoustic guitar, recorded note by note: every key plays a chord in your key and scale, strummed in one of 28 patterns that follow the tempo. This is robprane's port of it to Opus 2, a native .opmod with the guitar samples built in.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Chord | Swing |
| Green | Harmony | Humanize |
| White | Pattern (28 steps) | Spread |
| Orange | Voicing | none |

Push blue, green or white for the page-2 view of its knob. Otherwise it plays like the original: see [Strum in the hundekraft workshop](https://hundekraft.github.io/op1-workshop/).

## Who made it

Strum (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. Strum is by hundekraft, from the [OP-1 workshop](https://github.com/Hundekraft/op1-workshop) (GPL-3.0-or-later). The guitar is Jeff Learman's [Martin HD28 samples](https://jlearman.github.io/acoustic_guitar_samples/) (CC0). The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Strum (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `strum.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.strum)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
