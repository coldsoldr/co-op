# abyss

A spectral reverb with shimmer, drift and a freeze.

![abyss screen](screenshot.png)

## What it is

A **spectral reverb**. The sound is cut into short grains and analysed with an
FFT. For each frequency it keeps a level that fades at the decay time, with the
highs fading faster above the tone setting. That level is played back as a
wash with random phase. Shimmer moves some of the tail up by an interval on
every grain, so it climbs, and drift slowly smears it up and down in pitch.

The tail runs at a quarter of the sample rate, so it is dark and soft and
ends near 5 kHz. The dry signal is untouched.

## Before you start

- **On opus:** Opus 2 with core 2.31 or later; see On opus, below.
- An original OP-1 (the 2011 model) running **coop e10** or later. There is
  no hundekraft build.
- Install it from co-op's Plugins tab over USB, with coop chosen in
  Settings. It loads at the next power cycle.
- A plugin runs as firmware code, so back up your tape and sounds first.

## Controls

Pick it from the effect list (shift + T3) at any position, FX 1 or FX 2. The
list shows it as **abyss**. fn is Help held.

| Encoder | Turn | fn + turn | Click |
|---|---|---|---|
| blue | **decay**: 0.2 s to 20 s | **grain**: 40, 50, 64 or 80 ms | |
| green | **tone**: dark to bright (the highs fade faster above 1 to 5 kHz) | | |
| white | **shimmer**: how fast the tail climbs by the interval | **drift**: 0 to 1200 cents a second of pitch smear | **interval**: octave, fifth, octave + fifth |
| orange | **mix**: dry to wet | | **freeze**, a latch |

- Shift + turn is the OP-1's own fine adjust on the four knobs. Shift + fn +
  white is the fine step of drift.
- **Grain** sets the length of each slice. Short grains are tighter and more
  textured; long grains are smoother and arrive a little later (pre-delay
  about 60 to 120 ms). After a change, three dots at the top right show the
  new grain is starting; the old tail fades out quickly.
- **Freeze** holds the tail as it is, and new input stops feeding it. It
  isn't saved, and it switches off whenever the effect restarts.

## On opus

`abyss.opmod` is the coop build ported to Opus 2 by coldsoldr's
[op1-plugins](https://github.com/coldsoldr/op1-plugins): the same sound,
screen and controls. It needs Opus 2 with core 2.31 or later.

- Download `abyss.opmod` from op1-plugins'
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

A waterfall of the tail's spectrum: low frequencies on the left, the newest
frame in white at the front, older frames stepping back in blue. More decay
shows more frames. The green line over it is the tone: flat, then falling
above the damping corner. White arcs with a dot show shimmer lifting energy
up by the interval. The bar on the right is the mix, and an orange star at
the top right means freeze is on.

## Tips

- Long decay with shimmer at the octave and a little drift gives a slowly
  rising pad from any chord.
- Freeze a chord, then play over it with the mix around halfway.
- With shimmer high the tail keeps climbing: turn decay or shimmer down to
  let it go.

## What is saved

The four knobs and grain, interval and drift are stored with the sound.
Freeze is not.

## Credits and licence

- The reverb is coldsoldr's own work, inspired by Geraint Luff's Atlantis
  reverb (from its description, not its code). Its half-rate path uses the
  half-band filters of Mutable Instruments Clouds, by Émilie Gillet (MIT).
- Licence: GPL-3.0-or-later.
  Source: https://github.com/coldsoldr/co-op/tree/main/firmware/plugins/abyss
