# Mbira (HK)

*Hundekraft's plucked kalimba, as a native Opus 2 plugin.*

Mbira is hundekraft's kalimba: every note plucks a steel tine that rings in a wooden box and fades by itself, and bottle caps can buzz along. This is robprane's port of it to Opus 2, with the sound-hole wah and the original screen art.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Tine | Ring |
| Green | Buzz | Double |
| White | Gourd | Wah |
| Orange | Space | none |

Push blue, green or white for the page-2 view of its knob. Otherwise it plays like the original: see [MBIRA in the hundekraft workshop](https://hundekraft.github.io/op1-workshop/).

## Who made it

Mbira (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. MBIRA is by hundekraft, from the [OP-1 workshop](https://github.com/Hundekraft/op1-workshop) (GPL-3.0-or-later), and so is its screen art. The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Mbira (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `mbira.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.mbira)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
