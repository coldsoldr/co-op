# Arc (HK)

*Musica Obscura's singing arc, as a native Opus 2 plugin.*

Arc models William Duddell's singing arc of 1899, an arc lamp that works as an oscillator: from a clean sine to a reedy buzz to a scream as the current rises, with a second lamp that can lock, beat or go chaotic. It is ultralazr's, from Musica Obscura, and this is robprane's port of it to Opus 2, with a live oscilloscope on the screen.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Ballast | 2nd lamp |
| Green | Gap | Coupling |
| White | Current | Brightness |
| Orange | Hum | none |

Push blue, green or white for the page-2 view of its knob. Otherwise it plays like the original: see [Musica Obscura](https://github.com/ultralazr/op1-musica-obscura).

## Who made it

Arc (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. Arc is from [Musica Obscura](https://github.com/ultralazr/op1-musica-obscura) by ultralazr, from op1r, ported to kennel by hundekraft. robprane's NOTICE credits it to ultralazr and hundekraft (GPL-3.0-or-later). The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Arc (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `arc.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.arc)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
