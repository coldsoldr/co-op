# Moai (HK)

*fungiboletus's Minimoog-style synth, as a native Opus 2 plugin.*

Moai is fungiboletus's synth modelled on the Minimoog Model D: three oscillators and noise into a four-pole ladder filter, with a contour that sweeps it. This is robprane's port of hundekraft's kennel version to Opus 2, with 32 setups, 50 presets and four pages of deeper settings saved with the sound.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Setup and preset | depends on the view |
| Green | Cutoff | depends on the view |
| White | Emphasis | depends on the view |
| Orange | Contour | depends on the view |

Push a knob to change the view: blue home or advanced, green oscillators 1 to 3 or mod and noise, white filter or contour, orange analog. In each view the four knobs edit that view's settings. Otherwise it plays like the original: see [op-moai](https://github.com/fungiboletus/op-moai).

## Who made it

Moai (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. Moai is by fungiboletus ([op-moai](https://github.com/fungiboletus/op-moai), GPL-3.0-or-later), with its kennel port by hundekraft. robprane's NOTICE credits it to the moai contributors and hundekraft. The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Moai (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `moai.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.moai)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
