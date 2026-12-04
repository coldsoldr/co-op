# HITS

*A 24-pad drum synth with 17 models.*

A synthesized drum kit: 24 pads, each playing one of 17 models adapted from Mutable Instruments Braids, from kicks and metal to plucks and noise. Shape each pad's pitch, timbre and length, make pads choke each other, and add grit with Decimate.

## Controls

Choose HITS as the drum engine with shift + T1. Hold shift and press a key to pick the pad you edit.

| Encoder | Turn | Press | With shift held |
|---|---|---|---|
| Blue | Pitch | Next model | Color |
| Green | Timbre | Next choke group | Pad level |
| White | The model's own parameter | Next decimate depth | Low cut |
| Orange | Length | Fluke hold | High cut |

Pads in one choke group cut each other off. Decimate (12, 8 or 4 bit) works per pad, or for the whole kit with the **Decimate scope** and **Global decimate depth** settings. With FLUKE as the drum sequencer, HITS shows its lanes on the keyboard and orange toggles FLUKE's hold. Turning an encoder faster moves its value further, so long sweeps take fewer turns.

## Who made it

HITS is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Its models adapt Mutable Instruments Braids by Emilie Gillet (MIT), and SoundHack's +decimate inspired its bit reduction. Built with LizardMan's Opus plugin kit.

## Get it

FLUKE 2.0.4, HITS 1.0.4, FLUX 1.0.5 and GRIP 1.0.4 come as a set from the [device page](https://volkerjunginger.github.io/OP-1/fluke.html), each in its own zip or all four in one with the illustrated manual, for Opus core 2.57 or later on the original OP-1 (firmware 246). Back up, delete the older copies (and an old `hitsfluke.opmod`) from the `mods` folder on the OP-1's disk, eject and restart; then copy the new `.opmod` files to `mods`, eject and restart again. Update HITS and FLUX together. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/fluke.html#hits): downloads, every device and credits
- [Install, credits and source](https://github.com/VolkerJunginger/OP-1/tree/main/Fluke)
- [Illustrated manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/FLUKE%20v.2.0.0%20Manual.pdf)
