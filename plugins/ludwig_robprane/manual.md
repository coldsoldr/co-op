# Ludwig (HK)

*Hundekraft's rebuilt grand piano, as a native Opus 2 plugin.*

Ludwig is hundekraft's grand piano rebuilt from measurements of a real one, so you can stretch its overtones into bells, lengthen the ring or retune it to old temperaments. This is robprane's port of it to Opus 2, with eight temperaments, the Beethoven screen on T1 and a control guide on T2.

## Controls

On T1, from robprane's README:

| Encoder | Turn | Shift + turn |
|---|---|---|
| Blue | Hammer | Release |
| Green | Stretch | Attack (recorded or synth) |
| White | Sustain | Tuning (8) |
| Orange | Tone | Pedal |

Push a knob to set it back to the preset's value; shift and push orange to switch the sustain pedal. T2 shows the controls. Otherwise it plays like the original: see [LUDWIG in the hundekraft workshop](https://hundekraft.github.io/op1-workshop/).

## Who made it

Ludwig (HK) is by robprane ([robprane/opus-plugins](https://github.com/robprane/opus-plugins), GPL-3.0-or-later), a native Opus 2 port. LUDWIG is by hundekraft, from the [OP-1 workshop](https://github.com/Hundekraft/op1-workshop) (GPL-3.0-or-later). Its spectral model and recorded attacks come from the [Salamander Grand Piano V3](https://archive.org/details/SalamanderGrandPianoV3) by Alexander Holm (CC BY 3.0), and the Beethoven screen art is by Rackes (op-forums). The Opus 2 plugin kit is LizardMan's ([opus](https://github.com/LizardMan245/opus), GPL-3.0-or-later).

## Get it

Ludwig (HK) 1.0.0 needs Opus 2 (core 2.21 or newer) on the original OP-1; robprane tested it on Opus 2.0 build 9. Download `ludwig.opmod` from [the release page](https://github.com/robprane/opus-plugins/releases/latest), copy it into the `mods` folder on the OP-1's disk, eject and restart; it shows under shift and T1. If you have a `.knl` of the same engine in `mods/bridge`, remove it so it doesn't load twice. co-op lists it for reference and hosts no copy.

## Links

- [Release page](https://github.com/robprane/opus-plugins/releases/latest)
- [Source](https://github.com/robprane/opus-plugins/tree/main/plugins/hkport.ludwig)
- [robprane's README](https://github.com/robprane/opus-plugins#readme): every port's controls and install steps
- [PORTING.md](https://github.com/robprane/opus-plugins/blob/main/docs/PORTING.md): how the kennel engines were ported to Opus 2
