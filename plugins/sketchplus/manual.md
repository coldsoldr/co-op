# Sketch+

*Draw freely, then pull it onto the beat and into the key.*

Sketch+ is the OP-1's Sketch sequencer with a quantizer. Draw any number of lines with the knobs or by tilting the OP-1, and they play as drawn; the Quantize Page pulls them onto the beat and into one of 11 scales, as far as you like, and turning it back down brings the drawing back. Shake the OP-1 and the drawing warps like ink on liquid; shake it hard to clear it.

## Controls

Press Shift + seq, turn blue to **sketchplus**, then press seq. It opens on the Draw Page. The first time, a hand-drawn SKETCH+ is waiting there: shake the OP-1 hard to clear it. Shift works held, or tap it to keep the Shift row on; it doesn't change a push.

**The Draw Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Quantize Page | Draw X | Draw Y | Hold |
| Shift + turn | Speed | Move X | Move Y | Play direction |
| Push | Quantize Page | Erase / draw | Tilt on / off | Hold |
| Tilt on: turn | – | Edge | Slick | – |
| Hold + key | – | Jump to a beat | Jump to a note | – |

- **Draw:** green draws along the beat, white up and down. With Shift the cursor moves without drawing, and the next stroke starts a new line. Lines all play together; a flat stretch is one long note.
- **Erase:** push green and the cursor clears what it passes over.
- **Tilt:** push white and tilt the OP-1; the cursor rolls downhill like a marble and draws. EDGE sets what it does at the edge (STOP, ROLL round, or BOING back) and SLICK how fast it slides.
- **Shake:** a clear shake makes the drawing slosh, stretch and swirl; shake it tilted and it pours toward the low side. Shake hard until ERASE fills red to clear the drawing.
- **Hold:** push or turn orange and the drawing loops; PLAY restarts it with the tape. Shift + orange plays forward, backward or ping-pong. Speed runs from /4 to x16.

**The Quantize Page**

| | blue | green | white | orange |
|---|---|---|---|---|
| Turn | Division | Scale | Time | Pitch |
| Shift + turn | Octaves | Root | Offset | Bars |
| Push | Draw Page | – | Time 0 / 100 % | Pitch 0 / 100 % |

- **Time** pulls the lines onto the grid (1/4 to 1/32, triplets too) and **Pitch** into the scale, each 0 to 100 %. In between the drawing morphs, with notes gliding below 100 % pitch; neither changes what you drew.
- **Scale:** INT follows the OP-1's own key and scale (hundekraft's Scale or Chord), then chromatic, major, minor, dorian, mixolydian, harmonic minor, both pentatonics, blues and whole tone.
- **Octaves** squeeze the range, **Root** sets key and octave, **Offset** slides the drawing round, and **Bars** sets its length: 1, 2 or 4.

Away from the Sketch+ pages, hold a key to play the drawing transposed in its scale, as in the stock Sketch. Up to six notes sound at once. Synth and drums each keep their own drawing, and it stays after a restart. A drawing holds up to 512 points, and it plays whole semitones: a free line steps through the notes rather than sweeping. The stock Sketch sequencer stays as it was.

## Who made it

Sketch+ is by lessavyfav ([sketchplus](https://github.com/lessavyfav/sketchplus), GPL-3.0-or-later), after Teenage Engineering's stock Sketch sequencer, built on hundekraft's kennel SDK with its structure modelled on hundekraft's QUANT sequencer.

## Get it

On hundekraft, Sketch+ needs an original OP-1 running hundekraft 3.3.1 or newer. Download `sketchplus.knl` from [lessavyfav's releases](https://github.com/lessavyfav/sketchplus/releases/latest), add it under Your plugins in the [hundekraft workshop](https://hundekraft.github.io/op1-workshop/) and send it to the OP-1, or install it over USB from its card here.

op1r also ships its own build of Sketch+: tick it in [op1r's web patcher](https://pcppcp.github.io/op1r/web/), which installs it over USB.

co-op lists it for reference and hosts no copy.

## Links

- [Releases](https://github.com/lessavyfav/sketchplus/releases/latest): the download and the manual as a PDF
- [The manual](https://github.com/lessavyfav/sketchplus/blob/main/MANUAL.md): every control, tilt, shaking and quantizing in detail
- [Source](https://github.com/lessavyfav/sketchplus)
- [op1r's web patcher](https://pcppcp.github.io/op1r/web/)
