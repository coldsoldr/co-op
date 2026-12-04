# TANGLE

*A four-oscillator polyphonic synth.*

A polyphonic synth with four oscillators per note, each on its own wave. TILT spreads B, C and D in pitch around A, up to four times its frequency or down to a quarter, ROT shifts their phase, RAND morphs them towards smooth random and FOLD folds them. It plays four notes at once, on the OP-1's envelope.

## Controls

Choose TANGLE as the synth engine with shift + T1.

| Encoder | Turn | With shift held |
|---|---|---|
| Blue | TILT: spreads B–D in pitch around A | Oscillator A's wave |
| Green | ROT: shifts B–D in phase against A | Oscillator B's wave |
| White | RAND: morphs B–D towards smooth random | Oscillator C's wave |
| Orange | FOLD: folds each wave before the random morph | Oscillator D's wave |

The waves are sine, triangle, square, ramp up and ramp down. A sets the note's pitch; at zero TILT all four play at it, at +100% B, C and D reach 2, 3 and 4 times its frequency, and at −100% a half, a third and a quarter. New sounds start with all four at zero and every oscillator on sine. It uses the OP-1's own envelope and plays four notes at once, the newest taking priority.

TILT, TWIST or TRACE can move it: on a lane, choose INST and a colour, then raise its depth. The manual's recipes: a TILT lane on blue with a slow period and a little TANGLE TILT for moving pitch spacing, or TWIST's lane E on orange to move FOLD.

## Who made it

TANGLE is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Built with LizardMan's Opus plugin kit. It develops ideas from TILT and TWIST.

## Get it

TANGLE 1.0.0 is one of the four one to many devices, in one zip with the manual on the [device page](https://volkerjunginger.github.io/OP-1/one-to-many.html#tangle), for Opus core 2.31 or later on the original OP-1 (firmware 246). Delete older copies from the `mods` folder on the OP-1's disk and restart, then copy the `.opmod` files to `mods` in disk mode, eject, restart and enable them in Opus. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/one-to-many.html): download, every device and credits
- [Manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/One-To-Many-1.0-Manual-EN.pdf): controls and patch recipes
- [Install and source](https://github.com/VolkerJunginger/OP-1/tree/main/One-To-Many)
