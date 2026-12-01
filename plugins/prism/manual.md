# prism

A spectral delay: 24 bands, each with its own time and feedback.

![prism screen](screenshot.png)

## What it is

A **band-split delay**. The sound is analysed with an FFT and split into 24
frequency bands, and each band is delayed on its own. **Time** sets the base
delay. **Shape** and **pattern** spread the bands' times around it, so lows and
highs come back at different moments: rising or falling sweeps, arches,
zigzags or scattered echoes. Each band also has its own feedback, and damp
makes the high bands fade faster on each repeat. Bands alternate left and
right, so the repeats are wide.

Inside, it runs at half the sample rate between clean half-band filters. The
dry signal stays at the full rate.

## Before you start

- **On opus:** Opus 2 with core 2.31 or later; see On opus, below.
- An original OP-1 (the 2011 model) running **coop e10** or later. There is
  no hundekraft build.
- Install it from co-op's Plugins tab over USB, with coop chosen in
  Settings. It loads at the next power cycle.
- A plugin runs as firmware code, so back up your tape and sounds first.

## Controls

Pick it from the effect list (shift + T3) at any position, FX 1 or FX 2. The
list shows it as **prism**. fn is Help held.

| Encoder | Turn | fn + turn | Click |
|---|---|---|---|
| blue | **time**: 10 ms to 2 s, or 1/32 to 1 bar when synced | | **sync** on or off |
| green | **shape**: how far, and which way, the band times spread | **pattern**: ramp, arch, zigzag or random | |
| white | **feedback**: 0 to 95 % | **damp**: high bands lose more on each repeat | |
| orange | **mix**: dry to wet | | **freeze**, a latch |

- Shift + turn is the OP-1's own fine adjust on the four knobs. Shift + fn +
  white is the fine step of damp.
- **Sync** makes time follow the project tempo in divisions: 1/32, 1/16,
  1/8 triplet, 1/8, 1/4 triplet, 1/4, 1/2 and 1 bar. Echoes land on the beat
  and follow tempo changes.
- **Shape** in the middle puts every band at the base time. Turn it either
  way to spread them, and pattern sets the order.
- **Freeze** keeps the repeats going forever, and new input stops entering
  them. It isn't saved, and it switches off whenever the effect restarts.
- The first echo can't come sooner than about 35 ms, the analysis's own
  delay. Below that, time sets the gap between later repeats.

## On opus

`prism.opmod` is the coop build ported to Opus 2 by coldsoldr's
[op1-plugins](https://github.com/coldsoldr/op1-plugins): the same sound,
screen and controls. It needs Opus 2 with core 2.31 or later.

- Download `prism.opmod` from op1-plugins'
  [2.3.1 release](https://github.com/coldsoldr/op1-plugins/releases/tag/v2.3.1),
  copy it into the `mods` folder of the OP-1's disk (disk mode: shift + COM,
  then T3), eject and restart. It is a single file only; it isn't in
  `cs_fx.opmod`.
- Pick it from the effect list (shift + T3) on a synth or drum sound, or on
  the master in the mixer. Opus has no FX 2 slot for it.
- The controls are the ones above, with **fn** being Opus's FN key.
- At the synth and the drum it runs in mono (Opus's instrument sound is
  mono); its stereo is heard on the master.

## On screen

A sonar. Each band is a spoke, and time is the distance from the centre. The
blue ring is the base time, and the green outline joins each band's first
echo, so shape and pattern draw its outline. White ticks further out are the
repeats, shrinking as they fade. After each note a ring spreads out from the
centre and lights the echoes it reaches. The small ring in the middle grows
with the mix, and fills in orange while frozen.

## Tips

- Pattern ramp with shape turned well up gives echoes that sweep from low to
  high; turn shape the other way to sweep down.
- Random pattern with feedback high makes a glittering, scattered cloud from
  short notes.
- Sync on with 1/8 or 1/4 keeps everything on the beat while the bands
  smear around it.

## What is saved

The four knobs and sync, pattern and damp are stored with the sound. Freeze
is not.

## Credits and licence

- The delay is coldsoldr's own work. Its half-rate path uses the half-band
  filters of Mutable Instruments Clouds and the soft limit of Rings, by
  Émilie Gillet (MIT).
- Licence: GPL-3.0-or-later.
  Source: https://github.com/coldsoldr/co-op/tree/main/firmware/plugins/prism
