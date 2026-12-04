# TRACE

*Five envelope followers from one input.*

Five envelope followers from one input: A follows the level of the mic, line in, radio, USB or a Link Audio stream from Live, and B to E add more inversion and delay. Freeze a take and loop it, whole or a lane at a time, and send each lane to an instrument or envelope control and an effect parameter.

## Controls

Choose TRACE in the LFO slot of Synth or Drum with shift + T4, and turn it on.

| Encoder | Turn | Push |
|---|---|---|
| Blue | Loop length, when frozen | Freeze or unfreeze the whole take |
| Green | Inversion, or its MOD depth | INV / MOD |
| White | Delay, or its MOD depth | DELAY / MOD |
| Orange | The internal period, or envelope A–E as the source | MS / ENV |

Play audio above the capture threshold, then let it fall so TRACE can finish the take; blue then loops the last complete take (CAPTURE FIRST means none has finished yet). Each freeze starts at full length: turn blue left to shorten the loop, right to get the rest back.

**ENV page:** blue picks the input (mic, line L+R, line L, line R, radio, USB or LINK), green sets THR or SENSE (push to switch), white the attack and orange the release. Use short times for transients, longer ones for a smooth contour. For a quiet source, raise the modulation gain in TRACE's Opus settings, in 6 dB steps. A global freeze holds these settings while the loop plays.

**Lanes A to E:** hold shift and turn any encoder to step through the pages. On a lane page, push blue to freeze just that lane and turn it to trim its loop, while the others keep following the input; a freeze icon shows next to its letter. Green sets the lane's depth, white its instrument or envelope target (push to switch INST / ENV) and orange a separate effect target.

**With SYNC:** to follow a Link Audio stream from Live, set SYNC's Link Audio Receive to TRACE or FXRACK+TRACE and pick LINK (LINK WAITING means the stream or destination isn't set). USB is offered when Link Audio is off or SYNC is absent. With SYNC 2.0.10 or later sending Link Audio to Tape/Sampler, choose MIC to follow the built-in microphone while the tape records Live. When SYNC's pulse clock keeps one line side, TRACE offers the other.

## Who made it

TRACE is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Built with LizardMan's Opus plugin kit.

## Get it

TRACE 1.0.6 is one of the four one to many devices, in one zip with the manual on the [device page](https://volkerjunginger.github.io/OP-1/one-to-many.html#trace), for Opus core 2.69 or later on the original OP-1 (firmware 246); following the mic alongside Link Audio needs SYNC 2.0.10 or later. Delete older copies from the `mods` folder on the OP-1's disk and restart, then copy the `.opmod` files to `mods` in disk mode, eject, restart and enable them in Opus. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/one-to-many.html): download, every device and credits
- [Manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/One-To-Many-1.0-Manual-EN.pdf): controls and patch recipes
- [Install and source](https://github.com/VolkerJunginger/OP-1/tree/main/One-To-Many)
- [SYNC](https://volkerjunginger.github.io/OP-1/sync.html), for Link Audio from Live
