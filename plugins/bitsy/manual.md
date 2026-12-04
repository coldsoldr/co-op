# Bitsy

*A lo-fi delay with its read head wired through logic gates.*

Bitsy is a lo-fi delay whose read head runs through logic gates. A 16-bit counter passes through up to four operators, AND, OR, XOR and MSK, against a pattern you set on the knobs, so the echoes stutter, skip, swap places or play backwards in time with the bits. Shift gives the delay time, feedback, a sample-rate crush down to 500 Hz and the mix.

## Controls

Pick **BITSY** with Shift + T3 on a synth or drum sound, or as the master effect. It starts as a clean 1/16 delay with MIX at 100 %, so you hear only the echoes. Shift works held, or tap it to keep the Shift row on.

**The Main Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Bits 11 | Bits 10 | Bits 01 | Bits 00 |
| Shift + turn | Time | Feedback | Clock | Mix |
| Push | – | – | – | Operators Page |

The four knobs set the 16-bit pattern, 4 bits each. Blue's bits move the read by halves and quarters of the delay time, so you hear rhythmic jumps; orange's move it by a few samples, so you hear grit and buzz. Point an LFO at a knob and it plays the bits.

- **TIME:** 1/64 to 1/2 synced to the tempo, then free times from 0.5 Hz (2 seconds) up to 1 kHz, where the delay turns into a pitched buzz.
- **FEEDBACK** and **MIX:** 0 to 100 % in 5 % steps. The bent read goes round the feedback loop too.
- **CLOCK:** the delay's own sample rate, from 44K down to 500 Hz. Lower rates alias and grain; TIME stays the same length.

**The Operators Page** (push orange)

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Slot 1 | Slot 2 | Slot 3 | Slot 4 |
| Shift + turn | ROT 1 | ROT 2 | ROT 3 | ROT 4 |
| Push | – | – | – | Main Page |

Each slot is OFF, AND, OR, XOR or MSK, applied blue first. AND clears bits, so pieces repeat; OR sets them, so pieces get skipped; XOR flips them, so pieces swap places, and with every bit flipped the delay plays backwards. MSK chooses which pairs of bits the slots before it may bend. ROT rotates each slot's copy of the pattern.

The rows of dots show each slot's pattern in its knob's colour, and OUT is where the delay reads right now. When the slots pin every bit, Bitsy freezes: it stops recording and loops the last delay time. On the master it works on the mono sum.

## Who made it

Bitsy is by lessavyfav ([bitsy](https://github.com/lessavyfav/bitsy), GPL-3.0-or-later), an original design built on hundekraft's kennel SDK.

## Get it

Bitsy needs an original OP-1 running hundekraft 3.3.1 or newer. Download `bitsy.knl` from [its releases](https://github.com/lessavyfav/bitsy/releases/latest), add it under Your plugins in the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/) and send it to the OP-1. co-op can also install it over USB from its card, fetched from lessavyfav's repo and checked against its hash. co-op lists it for reference and hosts no copy.

## Links

- [Releases](https://github.com/lessavyfav/bitsy/releases/latest): the download and the manual as a PDF
- [The manual](https://github.com/lessavyfav/bitsy/blob/main/MANUAL.md): every control, the operators explained and seven recipes
- [Source](https://github.com/lessavyfav/bitsy)
