# Pitch Delay

*A pitch-shifting delay, from SoundHack's +pitchdelay.*

A delay that shifts the pitch of its repeats: two playback heads crossfade through the buffer, and feedback up to 200% sends the shifted sound round again, so echoes climb or fall with each pass. Octave and Loop Depth set the range and how much returns to the loop. A port of Tom Erbe's SoundHack +pitchdelay, on Opus and on op1r.

## Controls

| Blue | Green | White | Orange |
|---|---|---|---|
| Time | Feedback | Pitch shift (press for Octave) | Mix (press for Loop Depth) |

Octave runs from −3 to +3 and Loop Depth from 10% to 100%. The longest base delay is one second, and turning an encoder faster moves its value further.

On op1r, the shift runs from 0 to +12 semitones or just intervals; press white for Octave, and shift and press orange for Loop Depth.

## Who made it

Pitch Delay is by ESC_CODE (Volker Junginger) ([VolkerJunginger/OP-1](https://github.com/VolkerJunginger/OP-1), GPL-3.0-or-later). It ports Tom Erbe's +pitchdelay from SoundHack's Delay Trio, whose original code keeps its BSD-style licence. Built with LizardMan's Opus plugin kit. The op1r build is pcppcp's port of it.

## Get it

On Opus, Pitch Delay 1.0.1 is one of the three Delay Trio effects, for Opus core 2.31 or later on the original OP-1 (firmware 246): download its `.opmod`, or all three with the illustrated manual, from the [device page](https://volkerjunginger.github.io/OP-1/delay-trio.html#pitch-delay). Copy the `.opmod` to the `mods` folder on the OP-1's disk (remove older copies first), eject and restart, then pick it from a synth or drum effect slot. It is an instrument effect: on the master it passes audio through and shows "instrument only". When upgrading from an earlier version, choose the effect again and save the sound.

On op1r 78 it is the plugin file `pitch_delay.op1p`: tick it in [op1r's web patcher](https://pcppcp.github.io/op1r/web/) (Connect OP-1 installs it over USB), or download it here with op1r chosen in Settings.

co-op lists it for reference and hosts no copy.

## Links

- [Delay Trio device page](https://volkerjunginger.github.io/OP-1/delay-trio.html): downloads, controls and credits
- [Illustrated manual (PDF)](https://volkerjunginger.github.io/OP-1/manuals/delay-trio.pdf): every control and the original algorithms
- [Install, source and notices](https://github.com/VolkerJunginger/OP-1/tree/main/Delay-Trio)
- [SoundHack](https://www.soundhack.com/)
- [op1r](https://github.com/pcppcp/op1r)
