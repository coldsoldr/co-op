# Cathedral of the Hollow Saint

*A haunted hurdy-gurdy, in SammiBabe666's own release.*

Cathedral of the Hollow Saint is SammiBabe666's own release of their hurdy-gurdy synth, for hundekraft and Opus 2. Each note is a bowed string over a drone that follows your lowest note or holds a key, with a buzzing bridge that kicks in on tempo-locked wheel strokes, inside a stone room that darkens and tolls a distant bell. Push green for the Lo-Fi Relic, an old tape in a forgotten room; it's all synthesis, no samples.

This is the author's own build, from their repo. Hundekraft's workshop also carries its own port, listed on co-op as Hollow Saint.

## Controls

Choose **hollow saint** with synth, then Shift + T1. Each encoder plays one part of the instrument: turn it to set its sound, push it for its page 2. Every setting but the relic's on/off is saved with the patch.

| Encoder | Turn | Push (page 2) |
|---|---|---|
| blue: DRONE | The drone strings' level and colour: off at 0, dark and quiet low, rich in the middle, with a sub-octave high | The drone's key: FOLLOW (the lowest held note) or a fixed key, C to B |
| green: STRINGS | The melody string's tone: soft and almost flute-like, nasal hurdy-gurdy in the middle, bright and cutting | Lo-Fi Relic on; turning green then sets the tape's age. Push again: off |
| white: WHEEL BUZZ | The buzzing trompette and the wheel's pulse: breathing swells low, a mechanical tremolo in the middle, an aggressive rattle high | The stroke rate: steady, 1 bar, 1/2, 1/4, 1/8, 1/8 triplet or 1/16 of the tempo |
| red: CATHEDRAL | The room: dry and close, hollow and old in the middle, dark and huge with a bell on each note high | – |

- Only one drone sounds at a time, owned by the lowest held note, so a chord gets one drone.
- A fresh load starts at a steady wheel, so nothing pulses until you pick a stroke rate; the presets set their own.
- The room rings on through the T2 release: use a long release to hear it, and a full sustain to keep the drone even.
- The Lo-Fi Relic adds wow and flutter, saturation, a lower sample rate and fewer bits, dust and hiss, and switches without a click.

The release also has 8 presets (ash procession, bone flute, crypt drone, drowned bell, hollow saint, howling dog, midnight vigil, plague dance).

## Who made it

Cathedral of the Hollow Saint is by SammiBabe666 ([Project_Hollow_Saint](https://github.com/SammiBabe666/Project_Hollow_Saint), GPL-3.0-or-later). Artwork, synthesis and presets are original; its polyBLEP follows Hundekraft's EVA and its preset writer is adapted from Hundekraft's MBIRA.

## Get it

The repo's `hollow_saint-0.7.8.zip` holds both builds and the presets. `hollow_saint.knl` is for hundekraft 3.0 or newer on the original OP-1: add it under Your plugins in the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/). `hollow_saint.opmod` is for Opus 2, core 2.6 or later: copy it into the mods folder on the OP-1's disk. Don't load both through opus.bridge, as both claim the same sound type. The author reports the Opus build working on an OP-1; the hundekraft build has been tested in a simulator but not yet on the device. co-op lists it for reference and hosts no copy.

## Links

- [Download, install steps and the full guide](https://github.com/SammiBabe666/Project_Hollow_Saint)
- [The Opus build's notes](https://github.com/SammiBabe666/Project_Hollow_Saint/blob/main/opus/sammi.hollow_saint/README.md)
- [Demo video](https://github.com/SammiBabe666/Project_Hollow_Saint/blob/main/docs/media/hollow_saint_0.7.8_demo.mp4): rendered on a PC by the plugin's own code
