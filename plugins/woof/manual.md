# Woof

*Overdrive, distortion and fuzz, from a little grit to a howl.*

Woof is an overdrive, distortion and fuzz with seven models: tape, valve, amp, distortion, fuzz, a feedback loop that whines and chokes, and a bit mangler. DRIVE changes the grit but not the volume, and low cut, high cut, a compressor and the output level shape what comes out. On the screen, Pippi the dog barks your sound's waveform.

## Controls

Pick **WOOF** with Shift + T3 on a synth or drum sound, or as the master effect. It starts as RUFF at DRIVE 50 %. Shift works held, or tap it to keep the Shift row on.

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Model | Drive | Tone | Mix |
| Shift + turn | Low cut | High cut | Comp | Level |
| Push | – | – | – | Bypass |

| Model | What it is | TONE |
|---|---|---|
| RUFF | Tape: bright and dense, louder as it's pushed | Dark to bright |
| GROWL | A valve: soft, uneven clipping that sags | Dark to bright |
| BARK | An amp: two gain stages into a speaker | Presence |
| SNARL | Distortion: hard clipping | A low-pass, 500 Hz to 12 kHz |
| HOWL | Fuzz: huge gain, scooped mids, sputters as notes fade | Lows to highs |
| WHINE | Feedback that rings, ducks and chokes, into a wavefolder and a torn speaker | Where the whine sits, 104 to 860 Hz |
| BITE | Bits dropped, wrapped and scrambled | OP: AND, XOR or OR, and how much |

- **DRIVE** sets how hard the sound hits the model. Woof keeps the level steady as it goes up, except on RUFF.
- **MIX** is Woof against your dry sound; at 100 % you hear only Woof.
- **LOW CUT** starts OFF on the left and takes out more lows turning right (20 to 600 Hz); **HIGH CUT** starts OFF on the right and rolls the highs back turning left (16k to 1k). Both are 12 dB per octave.
- **COMP** squeezes the output and makes up most of the level it takes; **LEVEL** is -24 to +12 dB.
- **BYPASS** (push orange) switches smoothly to your dry sound. It isn't saved with the sound. If the OP-1 runs short of time for Woof, it passes your sound through and lights BYPASS.

The order is the model, then MIX, then the cuts, COMP and LEVEL on everything. On the master Woof works in stereo, each side through its own Woof.

## Who made it

Woof is by lessavyfav ([woof](https://github.com/lessavyfav/woof), GPL-3.0-or-later), an original design built on hundekraft's kennel SDK.

## Get it

Woof needs an original OP-1 running hundekraft 3.3.1 or newer. Download `woof.knl` from [its releases](https://github.com/lessavyfav/woof/releases/latest), add it under Your plugins in the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/) and send it to the OP-1. co-op can also install it over USB from its card, fetched from lessavyfav's repo and checked against its hash. co-op lists it for reference and hosts no copy.

## Links

- [Releases](https://github.com/lessavyfav/woof/releases/latest): the download and the manual as a PDF
- [The manual](https://github.com/lessavyfav/woof/blob/main/MANUAL.md): every control, WHINE and BITE in detail, and where each kind of distortion comes from
- [Source](https://github.com/lessavyfav/woof)
