# Heaven's Gates

*A trance gate as an LFO: a patterned gate on volume, pitch or any knob.*

Heaven's Gates is a trance gate that sits in the LFO list. It gates a synth or drum sound to a rhythm: its volume, its pitch, an engine knob, an envelope stage or an effect knob. 30 patterns and ten of your own, five shapes, a second target at its own rate, step editing and dice.

## Controls

Pick **HVNSG8S** with Shift + T4 on a synth or drum sound and play. It starts on 01 CLASS, a square gate on the volume at full depth. Each marked step of a pattern starts a period, one cycle of the gate. Shift works held, or tap it to keep the Shift row on.

**The Main Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Pattern | Depth | Shape | Mode |
| Shift + turn | Rate | Width | Rotate | Swing |
| Push | Step Edit Page | – | – | Settings Page |
| Hold | – | Random depths | Random shapes | – |
| Shift + hold | – | Random widths | Random rotations | – |

- **Pattern:** 30 rhythms, from straight sixteenths to gallops, claves and riffs, then USER 01 to USER 10.
- **Shape:** SQU, SIN, TRI, SAW or WAS. **Width** sets how long SQU stays open, moves the peak of SIN and TRI, and bends SAW and WAS.
- **Mode:** NORM plays the gate as set, FLIP inverts it, HOLD keeps it open.
- **Rate:** synced from 1/32 to 2/1 (at 1/16 a pattern lasts a bar), then free rates from 0.05 to 80 Hz. **Rotate** shifts the pattern by whole steps; **Swing** delays every second step.

**The Settings Page** (push orange)

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Target | Offset | Trigger | Pol 1 |
| Shift + turn | Target 2 | Depth 2 | Rate 2 | Pol 2 |
| Push | Step Edit Page | – | – | Main Page |
| Hold | Random targets | Random offsets | – | Random pol 1 |
| Shift + hold | Random targets 2 | Random depths 2 | – | Random pol 2 |

- **Target:** VOLUME, PITCH (up to two octaves, synth only), an engine knob, ENV A, D, S or R, or an effect knob.
- **Trigger:** SYNC runs on the tempo and restarts with the tape; KEY gives each voice its own pattern, started by its note; MONO restarts one pattern on every note; SHOT plays one pass.
- **Pol:** - pulls the target down while the gate is shut (the classic volume gate), + pushes it up while open, +- swings both ways.
- **Destination 2** (with Shift) moves a second target with the same gate, at its own depth, polarity and rate: a fast chop over a slow sweep, or three against four.

**The Step Edit Page** (push blue) gives each period its own shape, depth, width, target, offset and polarity. Shift + blue ties steps together; turning blue left past the first step offers RESET and CLEAR. Edits belong to the pattern, so every sound on it plays them, and they stay on the OP-1.

**Dice:** hold an encoder for half a second and every period gets a random value of that control, shown as ???. Turn the knob to even them out again.

It replaces the older Heaven's Gates effect (0.14 and earlier) and HEAVENS LFO; sounds that used them load with a stock effect or LFO, switched off.

## Who made it

Heaven's Gates is by lessavyfav ([heavens-gates](https://github.com/lessavyfav/heavens-gates), GPL-3.0-or-later), an original design built on hundekraft's kennel SDK.

## Get it

Heaven's Gates needs an original OP-1 running hundekraft 3.3.1 or newer. Download `hvnsg8s.knl` from [its releases](https://github.com/lessavyfav/heavens-gates/releases/latest), add it under Your plugins in the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/) and send it to the OP-1. co-op can also install it over USB from its card, fetched from lessavyfav's repo and checked against its hash. co-op lists it for reference and hosts no copy.

## Links

- [Releases](https://github.com/lessavyfav/heavens-gates/releases/latest): the download and the manual as a PDF
- [The manual](https://github.com/lessavyfav/heavens-gates/blob/main/MANUAL.md): every control and every pattern explained
- [Source](https://github.com/lessavyfav/heavens-gates)
