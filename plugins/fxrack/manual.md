# FX RACK

*A live effects rack and mono recorder in a synth slot.*

Turns a synth slot into a live effects rack. Pick an input (mic, line, radio, USB, a Link Audio stream from Live, or one of the other tape tracks), run it through an effect insert of your choice and then the native synth effect, and record the result as a mono WAV. With SYNC it can send the processed signal back to Live.

## Using it

In Synth, press shift + T1 and choose FXRACK.

| Page | What it does |
|---|---|
| T1 | Turn blue for the input: Mic, Line L+R, Line L, Line R, Radio, USB, Link, or a tape track. Push orange to start or stop recording. |
| T2 | The insert, marked by a green FX badge. Turn green to choose an effect, push green to open its editor; shift + green bypasses it. |
| T3 | The native synth effect, marked by a blue FX badge; shift + T3 opens its browser. |

For a tape input, choose the recording track in Tape first; FX RACK offers the other three. If its input becomes the recording track it mutes it and shows CHOOSE TAPE. It takes the track before its fader, so lower that fader to hear only the processed sound. A line side kept by Pulse Sync for its clock is not offered.

Recordings are 16-bit, 44.1 kHz mono WAVs of up to four minutes, in `mods/records` on the OP-1's disk.

**With Ableton Live (needs SYNC):** set SYNC's Link Audio Receive to FXRACK, pick the Live track under LINK SOURCE and choose Link on T1. To send the result back, give a separate Live audio track the input OP-1 → FXRACK Out and keep that track out of the feed to the OP-1. For plain USB audio instead, turn Link Audio off and choose a clock other than Link.

## Who made it

FX RACK is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). It plays the effects installed on the OP-1, each by its own developer. Built with LizardMan's Opus plugin kit.

## Get it

FX RACK 1.1.2 comes with SYNC 2.0.2 in one zip with the manual on the [device page](https://volkerjunginger.github.io/OP-1/sync.html). It needs Opus core 2.58 or later on the original OP-1 (firmware 246); its Link features need SYNC, which needs core 2.68. Copy `fxrack.opmod` to the `mods` folder on the OP-1's disk, eject and restart. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/sync.html): download, routing and credits
- [Manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/SYNC-2.0-FXRACK-1.1.2-Manual-EN.pdf)
- [Install, source and notices](https://github.com/VolkerJunginger/OP-1/tree/main/SYNC)
