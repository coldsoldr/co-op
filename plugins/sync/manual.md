# SYNC

*Clock and Ableton Link Audio for the original OP-1.*

Keeps the OP-1 in time with USB MIDI clock, an Ableton Link session or an analog pulse on the line input. With Link Audio it sends the mic, line input, FM radio, synth, drum, tape or master channels to Ableton Live over USB, and brings a Live track back into the tape or sampler, FX RACK or TRACE.

## Using it

Open the Opus menu (hold Synth + Drum + Tape + Mixer), press T2, pick SYNC with blue and open its settings. Clock and Link Audio are set separately, so you can follow MIDI clock while sending audio over Link. USB MIDI notes and CC pass in every clock mode.

| Clock | Source | Transport |
|---|---|---|
| Off | The OP-1's own clock | From the OP-1 |
| MIDI | MIDI clock over USB (turn on Sync for the OP-1 output in Live) | Start, continue and stop |
| Link | Tempo and phase of the Link session; the OP-1 joins over USB networking | Shared with Link Start Stop on |
| Pulse | An analog clock on Line In, on L+R, L or R | With AutoStart on |

Pulse reads 24, 48 or 96 PPQ, or quarter to thirty-second note pulses, with its own threshold and polarity.

**Sending to Live** needs Live 12.4 or later with Audio turned on in Live's Link settings. Set Link Audio to On in SYNC and choose the channels: Master, Tape 1-4 or both, Synth before or after its effect, and Drum. Mic, line and radio follow the OP-1 input menu; the line side kept for a pulse clock is left out. In Live, make an audio track with OP-1 as its input and set monitoring to In.

**Receiving from Live:** set Link Audio Receive to Tape/Sampler, FXRACK, TRACE or FXRACK+TRACE, then on SYNC's row in the mods list turn green under LINK SOURCE to pick the Live track. Auto takes Main/Master when there is one. FX RACK gets the stream in mono, TRACE in stereo (choose LINK on TRACE's ENV page).

Set both Clock and Link Audio to Off to give the OP-1 back its standard USB set-up.

## Who made it

SYNC is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0). Its pulse clock comes from his Pulse Sync 1.1.11. Link and Link Audio are C ports based on Ableton Link 4.1.1 by Ableton AG, used under its GPL option, and its networking is lwIP 2.2.1. Built with LizardMan's Opus plugin kit.

## Get it

SYNC 2.0.2 and FX RACK 1.1.2 come together in one zip with the manual on the [device page](https://volkerjunginger.github.io/OP-1/sync.html), for Opus core 2.68 or later on the original OP-1 (firmware 246). Copy `SYNC.opmod` to the `mods` folder on the OP-1's disk (shift + COM, then T3), eject and restart. co-op lists it for reference and hosts no copy.

## Links

- [Device page](https://volkerjunginger.github.io/OP-1/sync.html): download, routing and credits
- [Manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/SYNC-2.0-FXRACK-1.1.2-Manual-EN.pdf)
- [Install, source and notices](https://github.com/VolkerJunginger/OP-1/tree/main/SYNC)
