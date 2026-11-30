# coop plugins (Phase 4)

The plugin system of the plan of record: coop's own stereo ABI, kennel 3.1's file format and loader, a porting guide
for kennel and opus plugins. This document is the working record; `sdk/` holds the public headers.

## Milestone P1: loader + FX host (2026-11-03) [I until the device test]

**What exists.**
- `sdk/coop_plugin.h`: ABI version 1, effects only. An FX plugin exports one `coop_fx_t` (`magic` "COFX", `api`,
  `flags`, `init(slot)`, `render(slot, l, r, params, n)`): the master bus as two int32 planar buffers (the int16
  bus widened by 16 bits), 64 samples in place, four Q15 knobs in `params`.
- File format: kennel's plugin file (`third_party/kennel/docs/plugin-format.md`) with the magic `COOP` and
  `api_version` = `COOP_PLUGIN_API`; everything else byte-compatible, so kennel's packer and relocation checks
  apply unchanged. `tools/plugin/pack.py` + `reloc.py` + `merge.ld` are kennel's tools adapted (magic, the coop
  SDK and `core/include` on the include path, C++ sources through `bfin-elf-g++`, `<id>.coop` output).
  `plugins/Makefile` packs every `plugins/<id>/plugin.json` to `build/plugins/<id>.coop`.
- Loader: `core/sdram/plugin_load.cc/.h` are kennel's `kn_load.c/.h` with the magic swapped, compiled as C++.
  `core/sdram/plugin_host.cc` lists `/yaffs2/plugins` at boot (from the tape mount hook, main thread), reads each
  `.coop` whole into a 1 MiB staging block from heap 0, parses and checks it, relocates it into its own heap-0
  block (aligned 32, never freed), checks the entry object (magic, api, callbacks inside the plugin's code), calls
  `init`, and then publishes it to the audio thread. Any failure skips the file with a reason; the stats file's
  `plugins` line carries `seen / loaded / failed` and the last refused file's name and reason.
- Host: the master insert slot (`master_suite.cc`, image flag bit 0) runs the loaded plugin instead of the built-in
  stereo delay. P1 hosts one FX plugin (the first loaded); P2 brings slots, the parameter model and pages.
- Exports: `sdk/coop_exports.cc` is the append-only table of core symbols a plugin may import (empty in P1).
- First plugin: `plugins/stereo_delay` (the built-in delay's DSP from `core/include/coop_fx.h`, lines in its own
  .bss, 984 bytes packed, no imports). Its gate is bit-identity with the built-in delay.

**Building and testing.**

```sh
make -C core/sdram combined                     # the core (loader + host inside)
make -C plugins                                 # build/plugins/stereo_delay.coop
# an op1emu NAND with the plugin at /yaffs2/plugins (tools/make_nand.py uses op1emu's provision_nand.py):
mkdir -p build/nand_overlay/plugins && cp build/plugins/stereo_delay.coop build/nand_overlay/plugins/
python3 -I tools/make_nand.py --provision ~/op1emu-work/provision_nand.py --firmware ~/Downloads/op1_246.op1 \
    --mkyaffs2 ~/op1emu-work/yaffs2utils/mkyaffs2 --overlay build/nand_overlay --output ~/op1emu-work/plug_pristine.bin
```

Gate: `tests/sim/det_chord.txt` on an image with `g_coop_master_flags=1`, once on the pristine NAND (built-in
delay) and once on the plugin NAND (the file): the two dumps must be sample-identical, and the stats text must say
`plugins seen 1 loaded 1 failed 0`. **Passed 2026-11-03:** `plugins seen 1 loaded 1 failed 0`; the two dumps have the
same level and width (0.2155) and match within 10 LSB once aligned on the onset (the plugin NAND boots on a different
block boundary, docs/emulator.md); no fault. With no image flag the loaded plugin alone drives the slot, and the
pristine NAND stays transparent (`loaded 0`).

**On the device.** The SysEx channel writes files now (P1b, docs/sysex.md: PUT_BEGIN / PUT_DATA / PUT_END /
DELETE, the host page's Install button): `stereo_delay.coop` goes to `/yaffs2/plugins`, a power cycle loads it,
and a loaded plugin drives the master slot without any image flag, so the stock-transparent master suite stays
transparent until a plugin is installed. Package `op1_246_coop_p1_plugins.op1`.

## Milestone P2: FX plugins at the stock positions (2026-11-03)

Kennel 3.1's mechanism (dispatcher.c, kn_boot.c), ported:
- **The filter type is hijacked.** The stock filter FX object's vtables (mono 0x01910C94 for the synth and drum
  positions, the stereo master wrapper 0x01910CB4; entry 2 render, entry 3 init) point at `coop_fx_render_mono /
  init_mono / render_st / init_st` (plugin_host.cc). The selector `params[4] = 0x5300 + n` names plugin n; with no
  plugin the stock filter runs as before.
- **Names in the stock FX list.** At boot every loaded plugin gets a `fx_types` row in the factory database (its
  type name = the id with spaces, `default_params` = the four knob defaults mapped into the filter's ranges, then
  the selector). The stock list shows the row; the fx_types name compare at 0x019AAD8E is replaced (a JUMP.L to a
  region-C trampoline -> `coop_fx_name_eq`) so a plugin's name resolves to the filter type, as does a saved sound
  naming a plugin that is gone (it loads as the filter instead of asserting).
- **Numbers persist**: a name -> number map in the user database (table `coopplugins`), files take 32..63; a file
  that disappears keeps its number marked absent, so saved sounds stay valid.
- **Positions.** 0 synth and 1 drum are mono in stock: the plugin gets L = R = the instrument's mono sum, its
  output's mono goes on down the stock path and its difference is added to coop's side buses
  (`coop_stereo_side_rw`), so a stereo effect can make width, but it does not yet see the instrument's per-voice
  placement (fixed in P2b below). Position 2 (master) is true stereo in place. One plugin instance per
  file: selected at two positions at once it shares its state (fixed in P2b below).
- **Knobs**: the slot's four knob words as stock keeps them, kept inside the filter type's ranges every block
  (kennel's guard; the stock parameter reader asserts outside them). The core-owned coarse/fine model is P2b.
- P1's master-insert path is retired (plugins play only when selected).

Emulator (2026-11-03, `tests/sim/det_fx_select.txt` on the plugin NAND): the stock FX list opens with shift + key 3 on the synth page, the blue encoder moves it (8 steps per item), the plugin row is last; selected, the mono dispatch ran 15,083 blocks through the plugin (`plugins ... mono_calls 15083 plugin_blocks 15083`), the chord played, no fault; the plugin page shows the stock filter screen until P3.

## Milestone P2b: per-instrument side buses, an instance per position (2026-11-03)

- `stereo_bus.cc` keeps one difference pair per instrument (synth, drum): the voice hooks accumulate into their
  instrument's pair, each pair has its own decimator, DC block and tail, and the mix loops and the record tap take
  the sum (`coop_sat16(synth + drum)`), built once per block after the inserts ran. Spread 0 and no plugin give the
  same samples as before (the sum of one live pair and a zero pair).
- `coop_stereo_side_rw(instr, &l, &r)` hands an insert its instrument's decimated pair (zeroed when nothing is
  panned there). The host builds the plugin's input as `L = sat(mono + dL)`, `R = sat(mono + dR)` and writes the
  output back as the new mono (`(l + r) / 2`, down the stock path) and the new difference (`l - m`, `r - m`), which
  replaces the instrument's side: a stereo effect's image survives, including echoes that follow the placement.
- One relocated instance per position: `plugin_host.cc` relocates each file three times (synth, drum, master), so a
  plugin selected at two positions at once keeps two states; memory is three times the file's load size (the
  stereo delay: 3 x 129 KiB of heap 0).

Emulator (2026-11-03): with no plugin the chord scenario is sample-identical to P2 and the record scenario to T4e (the split is transparent); with the plugin at the synth position (`det_fx_select.txt`) the echo tail after the release keeps its side energy (mid/side 189/45, 84/14, 64/4 per 200 ms against P2's 193/30, 85/5, 64/1): the repeats follow the placement now.

## Stereo bus v2 step S1: stock effects in stereo at the instrument positions (2026-11-03)

The owner found the P2b flaw on the device: a stock effect at the synth position ran on the mono sum while the
per-voice side signal bypassed it (`docs/stereo-bus-v2.md`). S1 makes every effect at an instrument position, stock
or plugin, run on the whole stereo pair:
- all eight stock mono FX vtables (render, init) point at `coop_fx_render_mono` / `coop_fx_init_mono`; the stock
  mono render no longer runs on the mono bus;
- a stock type is run as its stereo class (the master's), constructed by coop in its own memory on the position's
  init (`st_make`), with its own line for delay and cwo; a plugin runs as in P2b;
- the stats `plugins` line adds `stock_st_blocks` (blocks a stock stereo twin rendered) and `stock_st_made`
  (constructions); the build tag is `s1`.

Limits: the stock delay sums L and R into its line, so its echoes are centred (as on the master). Grid and spring
shared one fixed tank between an instrument position and the master until the clean-ups after S2
(`docs/stereo-bus-v2.md`). The FX list of R246
has no filter row (cwo, delay, grid, nitro, phone, punch, spring, then the plugin rows); the filter type only carries
plugins.

## S2: the second effect slot (2026-11-03)

Every plugin is relocated five times now: synth, drum and master for slot 1 (P2b), plus instrument slot 2 and master
slot 2 (`docs/stereo-bus-v2.md`, S2). A plugin in slot 2 gets `init(3)` / `init(4)` and the same `render` call as at
slot 1, with the four knob words in the filter ranges and `params[4] = 0x5300 + n`. Memory (until e8, which keeps an effect's state in a position buffer and relocates it once; old-model files still load this way): five times the load size
(the stereo delay: 5 x 129 KiB of heap 0); a plugin that no longer fits fails to load with "plugin memory full".

## Next

- P1b: SysEx `FILE_PUT` / `FILE_DELETE` (kennel's devupd framing, 64-byte chunks) so plugins can be installed from
  `tools/coop_sysex.html` while the device runs; then the device test of P1.
- S3 (built): the instrument bus is a true stereo pair from the voice hook (`docs/stereo-bus-v2.md`). One
  instrument effect runs on both instruments, as in the stock.
- S2: a second FX slot per instrument and on the master.
- Then: the core-owned parameter store with coarse/fine, pages,
  the knob bindings; saved sounds with the `"coop"` JSON member.
- P3: engines: started 2026-11-09, `docs/engines.md` (E1 the host and the reference engine `saw`, E2 plugin screens,
  E3 rings). Later: LFO and sequencer objects; the L1 and big-buffer leases (`kn_l1.c` model).
- The porting guide (kennel 3.1 and opus to coop) and the first ports from `te-op1-cfw/ports`.
- Updates without reflashing (the owner, 2026-11-04; planned after the P3 screens). Plugins already install over
  SysEx. The coop core itself is linked into the firmware image, so today every core change is a flash. Plan: a small
  stable loader flashed once, which loads the core from a file on the OP-1's disk at boot (integrity check, and a key
  held at boot skips the file: `docs/brick-safety.md` first). The web app then installs the core as it installs
  plugins; only a change to the stock hook sites still needs a flash. Opus 2 works this way (a patched core, then
  plugin files), and its patcher builds the package in the browser from the owner's own stock file. [I]
  hundekraft 3.1.4 does it another way: its USB update (kennel `devupd/du_fw.c`) sends a binary patch made against
  the firmware already installed (`/yaffs2/OP1_vdk.ldr`, checked by size and CRC32); the OP-1 applies it, checks the
  result is an R246 OP1_vdk, writes it to flash itself with a journal and rollback, and only then reboots. So the
  owner needs the `.op1` once, then only a cable. coop already has a SysEx file channel, so either route fits; the
  loader keeps flash writes rare, the patch route keeps one image. [I]
- Lessons from the other two firmwares for P3 (from their sources and docs, not measured here) [I]:
  - hundekraft (kennel 3.1): hand-written Blackfin assembly for the heavy inner loops (31 kernels), and plugins that
    use the iter voice objects and the L1 scratch beside them directly.
  - Opus 2: an L1 data allocator (about 25 KB for all plugins); an audio pool the display does not share (ordinary
    pool memory reads about twice as slow while a frame goes out); about 107 cycles per 32-byte line an audio block
    touches outside L1; stock effect inits off the audio thread (grid's takes 1.65 M cycles); every plugin call
    timed, a measured budget per plugin, and a plugin over it switched off.
  - Neither has a stereo voice path or 32-bit working values; coop keeps those.

## C++ ports and the packer (2026-11-10, the rings port)

- `tools/plugin/pack.py` links with `ld -r --force-group-allocation`, as te-op1-cfw's `knl_pack.py` does: C++ inline
  variables, out-of-line inline functions and template instances sit in COMDAT groups, which a relocatable link
  otherwise keeps as sections of their own (`.text._ZN...`), and the packer refuses those. saw and stereo_delay pack
  byte-identical with and without the flag.
- Globals whose type has a constructor (kennel's `FFloat` members, any class with default member values) give the
  plugin a `.ctors` section, which the packer refuses (no static constructors, guidelines §2.1): keep such objects
  as raw `.bss` storage and set them up in `init`, as rings does for its voice states and reverb.
- The packer runs the compiler quietly: compile a port's sources once by hand with the packer's flags to see its
  warnings (`plugins/rings/README.md` lists the flags through `plugin.json`).
- Port notes for rings: `plugins/rings/README.md`, `docs/engines.md` E3.

## Performance rules for plugins

Every plugin follows `guide/plugin-guidelines.md` (the contract: controls, parameters, screens, stereo, porting) and `docs/plugin-performance.md` (the SDK guide: the block budget, the per-sample loop rules, how a
plugin is measured with the stats file's cost line). A plugin over 60 k cycles a block is a bug to fix before release.

## p6k (2026-11-08): the built-in stereo delay is gone

Milestone B's demo slap echo in the master suite (`g_coop_master_flags` bit 0, the line at 0x02d00000) was removed
at the owner's word; bit 1 (the master suite) remains. The P1 gate above ("bit-identity with the built-in delay")
is history: `plugins/stereo_delay` is now the reference plugin on its own, gated by its op1emu WAV. The master's
second slot (S2) is the way to an effect on the master bus. In the same package the SDK header describes the
`params` the host really passes (range units, `sdk/coop_plugin.h`), and `HELLO` reports the package tag plus a
capabilities byte (`docs/sysex.md`).

## Effect controls (e6, 2026-11-11): fn + turn, its fine, clicks and latches at every position

Effects get the declared controls engines have had since e4 (`docs/engines.md` "Controls"), with two additions the
eleven kennel effect ports need: a **fine** pairing for fn + turn, and **latches**. The owner's decisions are in
`docs/ui-features.md` §14, the rules in `guide/plugin-guidelines.md` §3, §4, §4.1. Built and gated in op1emu; the
device test is pending (`docs/device-tests.md` "e6").

**Declaration** (`plugin.json` "controls", up to eight; `tools/plugin/pack.py` checks it and packs extension tag 6):

| Field | Saved control (`steps`, `continuous`) | Latch (`latch`, effects only) |
|---|---|---|
| `id`, `name` | as e4: id `[a-z0-9_]`, name 1-8 stock glyphs, lower case | same |
| `action` | `click`, `shift_click`, `fn_turn`, `fn_click`, `shift_fn_turn`, `shift_fn_click` (a continuous one: turns only) | a click action |
| `encoder` | `blue`, `green`, `white`, `orange` | same |
| `word` / `bit` | `word`: 5, 6 or 7, one control each | `bit`: 0..15 of `params[8]`, one latch each; no `word` |
| `default` | step index / Q15 (0..32767) | none (a latch starts off) |
| `steps` | `steps`: 2..16 names (1-8 glyphs) | none |
| `detents`, `wrap` | as e4 / e5 (steps) | none |
| `fine` | `true` on a continuous `fn_turn`: shift + fn + turn on that encoder is its fine; nothing else may sit there | none |
| `step` | continuous only: Q15 a detent on the control's own action, 1..32767 (default 328 = 1 %) | none |
| `fine_step` | with `fine` only: Q15 a detent on shift + fn + turn, 1..`step` (default `step` / 16, remainder carried) | none |
| `random` | default true: randomise draws it (steps within the count, continuous 0..32767); `false` keeps it (input gain) | never drawn (`random: true` is refused) |

Worked examples (what the ports declare):

```json
{"id": "gain", "name": "gain", "action": "fn_turn", "encoder": "blue", "word": 5, "kind": "continuous",
 "default": 16384, "fine": true, "step": 1365, "fine_step": 273, "random": false}
{"id": "mode", "name": "mode", "action": "click", "encoder": "green", "word": 6, "kind": "steps",
 "steps": ["shift", "ring"], "default": 0}
{"id": "hold", "name": "hold", "action": "click", "encoder": "green", "kind": "latch", "bit": 0}
```

**What render receives.** An effect with controls gets the core's params block, at least 16 words
(`COOP_FX_PARAMS_MIN`): `params[0..4]` as before (the four turns in the filter type's range units, the selector);
`params[5..7]` the three words, clamped by the core to each control (step index 0..n-1; Q15 0..32767 for continuous;
0 where nothing is declared); `params[8]` (`COOP_FX_LATCH`) the latch bits (bit b = the latch with `"bit": b`, 1 =
on); `params[9..15]` 0. A continuous control moves `step` Q15 a detent (default 328, 1 %) and its fine `fine_step`
(default `step` / 16 with the remainder carried: 20.5 as 20 and 21 for the default; 1,600 detents across the range);
both clamp at 0 and 32767. A steps control moves one step per `detents` detents and a click steps once, wrapping.

**Input gain, the owner's steps (2026-11-11):** kennel's ~0.5 dB a detent on fn + turn and ~0.1 dB on shift + fn +
turn. The ports' gain word is Q15 across +-6 dB (GainQ14: -6 dB at 0, 0 dB at 16384; tape_drive's (w - 16384) x 4 Q16
octaves, also +-6 dB), 2730.7 Q15 a dB, so declare `"step": 1365` (0.4999 dB) and `"fine_step": 273` (0.09998 dB):
88 coarse detents or 120 fine ones from the bottom to the top. `step` and `fine_step` work on engines too. A file that
declares neither packs byte-identically to e6 before them and turns by 328 / (328 / 16) as before. They pack as a 12th
and 13th field after the flags (`... name <empty> flags step fine_step`, 0 = the default); a core that predates them
(an earlier e6 dev build) ignores the rest of the line.

**What a port must do:**
- Read `params[5..8]` once at the block start and use those values for the whole block (a turn or click lands between
  blocks; a latch flips at a block boundary).
- Clamp what it reads, even though the core clamps: a stored word is whatever a sound holds.
- Treat a latch as state that may be cleared under it: the core clears a position's latches whenever the effect's
  `init` runs there (selected, a sound change, and the stock switching between synth and drum: it restarts the
  instrument effect, so a freeze at the synth or drum position is off after a visit to the other instrument; the owner
  accepted this on 2026-11-11, `docs/ui-features.md` §14) [C op1emu].
- Declare `"random": false` on a control a random draw must not move (input gain: a level jump); everything else
  saved is drawn by randomise.
- Not keep its own copy of a saved word across `init`; not write `params`; not read past `params[15]`.
- Declare `defaults` for the four turns as before; the saved words' defaults come from the controls (the packer sets
  the page-2 defaults from them; never write `page2_defaults` next to `controls`).

**Where the words live.**
- Slots 0 (synth) and 1 (drum), FX 1: the sound's stock FX words 5..7 (`0xFF801444 + 16 * inst`, `0xFF8015C4 +
  16 * kit`), written live and then through `Patch::SetFxParams` (as the randomiser does), so they are saved in the
  sound's `fx_params[5..7]`. The filter type's words 4..7 accept 0..32767 at the boot check [C op1emu: the e6 probe
  `filter_ranges` printed `[0,32767,0]` for each].
- Slot 2 (master), FX 1: `0xFF8016C4` words 5..7, then op1.db's master row through the stock's own writer
  (`master_db_save` 0x019D9B94, `symbols/sdram.sym`), from the main loop once the turns stop for ~0.5 s. Without it
  the words were lost at a power cycle [C op1emu].
- Slots 3 and 4 (FX 2): coop's slot record (`plugin_host.cc` g_s2 ext), saved in `/yaffs2/user/coop_slot2.bin` after
  the v3 record (`'X', 1`, then 6 int16 words). The version byte stays 3, so a core before e6 still reads the file.
  Choosing another effect in FX 2 starts its words at the plugin's defaults.
- The render takes slot 0-2 words from the shown sound's stored words when their selector equals the one the stock
  passed, else from the stock's params (`from_params` counts those; 0 in every e6 run).

**Compatibility.** pack.py sets the file's page-2 flag (`KN_FLAG_PAGE2`) for an effect with controls; a core before
e6 refuses such a file ("plugin flags not supported yet"), so a port never runs with zero words and no latch word.
A file without "controls" packs byte-identically to e5 (stereo_delay, saw, rings, probe_alu checked) and gets exactly
the params it got before (the stock's pointer at slots 0-2, the 8-word block at 3-4).

**Randomise** (the owner, 2026-11-11; `core/sdram/coop_random.cc`, `engine_ui.cc coop_fx_ui_randomise`): synth or drum
key + right arrow on the effect page draws the saved controls of the effect in focus, per control, as for engines:
steps within their count, continuous over 0..32767, skipped with `"random": false`; latches never. FX 1 (synth, drum):
with the four turns, as before, all written through `Patch::SetFxParams`. FX 2 of the instrument holding a plugin
(refused before e6): its four q15 knobs and its words, back with the left arrow as the other draws. The master has no
randomise (the key combination is the synth / drum key's). The stats count draws in `fxctl random`.

**Display.** On FX 1 the stock shows the filter type's page; on FX 2 coop's page. The core draws the control's name
and value top left in the encoder's colour for ~1.2 s over either (latches show `on` / `off`). e9 (below) adds effect
screens: an effect that ships one shows it instead of those pages, with the same popup over it.

**Found and fixed on the way.** An FX 2 holding the stock filter (what an empty FX 2 takes when FX 1 is a plugin) is a
coop twin of the stereo filter class, whose init and render the package points at `coop_fx_init_st` /
`coop_fx_render_st`. Its construction reset the master plugin (`g_cur[2] = -1`: the master effect started again and,
with e6, lost its latches) and its render would have restarted the master plugin every block while it ran. The twin
now passes straight to the stock filter (`plugin_host.cc st_twin`).

**Stats** (`coop_stats.txt`, line `fxctl`): `fx` effects with controls, `turns`, `fine`, `clicks`, `latches`,
`ignored` (an undeclared layer), `cancelled` (a click that became a combo), `popup_frames`, `from_params`,
`master_saves`, and per position `pN=blocks i inits : w5/w6/w7/latch` (what the render was last given).

**Test plugin and scenarios.** `tests/plugins/test_fx` (gain on fn + blue with fine, polarity on the green click,
depth on fn + white, mute latch on the orange click; it multiplies by the gain, inverts, mutes).
`tests/sim/det_fx_controls.txt` walks the five positions; `tests/sim/det_fx_reload.txt` power-cycles the NAND it
leaves. Packer checks: `tests/tools/test_pack_controls.py`.

## Port: bitcrusher (2026-11-11, e6 controls)

te-op1-cfw's kennel bitcrusher (`ports/knl/bitcrusher`, 5aa314b; DSP `ports/fx/src/crush/crush.h`, coldsoldr) as
`plugins/bitcrusher/` (self-contained: `src/crush.h`, `op1/support.cc`). Notes in `plugins/bitcrusher/README.md`.
- Turns rate / bits / jitter / mix as kennel (`params[0..3]` normalised from the filter ranges in the render, rate
  and bits mirrored: clockwise = more). Kennel's blue page word 5 (input gain, -6..+6 dB) is the declared `fn_turn`
  `gain` on blue, `"fine": true` (shift + fn + blue), `"random": false`. No other presses upstream; no latch.
- The stereo core runs at every position (kennel: stereo at the master only). Q31 buffers: the crusher reads the top
  16 bits, the dry side keeps the low bits; bit-identical to upstream << 16 (`tests/host/bitcrusher`, 40,000 blocks,
  0 mismatches) [C host].
- Do not set plugin.json `"stereo"` on a coop effect: the loader then checks kennel's `op1_fx_stereo_t` layout
  (callbacks at +0, +4, +12) and a `coop_fx_t` fails it ("stereo callback outside plugin text") [I: read in
  `plugin_load.cc`, not run].
- 1,680 bytes packed (with the gain steps), load 1,356 (x5 = 6,780; e8: 1,860 packed, load 1,476 once, scratch 32 a position); simulator compute 5.3 k / 6.7 k cycles a block
  avg / max [C simulator]; op1emu gate passed 2026-11-11 (below); device pending.

## Port: drive (kennel effect, 2026-11-11) [C host + GNU simulator + op1emu; device pending]

`plugins/drive/` (README there): te-op1-cfw's oversampled soft-clip overdrive (`ports/fx/src/drive`, commit 9ced415;
the kennel plugin `ports/knl/drive` 0.2), self-contained: `src/drive_dsp.{h,cc}`, `src/drive_bfin.S` (six passes,
`tools/asm_lint.py`: 0 flagged), `src/drive_tables.h` (generated by `gen_drive_tables.py`), `op1/support.cc`,
`LICENSE-MIT` (Clouds' halfband coefficients).
- Controls: the four turns as kennel's (drive, tone, bias, mix; `params[0..3]` normalised from the filter type's range
  units as `op1_fx_param_q15` did); kennel's blue page-2 word 5 (input gain, `knl::GainQ14`) is fn + blue with
  `"fine": true`, `"random": false`. Nothing else upstream had a press. No latch. No `"stereo"` flag (a `coop_fx_t` is
  stereo by ABI; the flag means kennel's `op1_fx_stereo_t` layout and the loader would refuse the file).
- What went: the constexpr double maths (tables generated as integers, checked entry for entry against upstream's
  constexpr ones), `knl::Fine` (the stock shift byte 0x01DD7F78; the core's fine replaces it), the filter range table
  read at 0x01DE5C50 (a constant row), the mono split and the fused mono wet kernel (coop has no mono position), the
  tests-only no-oversampling path, the DriveParams default member initialiser (a static constructor otherwise).
- Stereo: upstream's packed path (L low halves, R high, one dual MAC) at every position; no L == R shortcut.
- Size: 9,608 bytes packed, load 9,948 (x 5 = 49,740 bytes of heap 0); no imports; `.bss` 1,584. e8: 9,464 packed, load 8,480 once, `.bss` 20, scratch 1,600 a position.
- Tests (`make -C tests/host/drive all sim`): the plugin's render on the int32 bus against upstream's DSP behind
  kennel's stereo glue over 20,000 random blocks (knobs jumping, sweeping, out of range; gain word changing; re-inits),
  bit-identical on the host (C passes) and in bfin-elf-run with the device build (assembly passes) against upstream's
  C; mix 0 = the input bit for bit. Simulator cost: 5,539 a block still, 7,578 avg / 8,042 peak moving (upstream's own
  figure 4,651 / 5,009 stereo; kennel ran 3,235 / 3,605 mono at the instruments).
- op1emu gate passed 2026-11-11 (below): drive is row 2 of the alphabetical FX list (confirmed),
  `tests/sim/det_fx_drive_select.txt` picks it with `ccw 96` then `cw 16`. 9,616 bytes with the gain steps.

## ensemble (2026-11-11): the kennel ensemble on e6

`plugins/ensemble` (0.3): te-op1-cfw's kennel ensemble (`ports/knl/ensemble` 0.2) with its DSP copied into the plugin
(`src/`: the core of `ports/fx/src/ensemble`, Clouds' halfband path, `half_rate.h`), the upstream's constexpr double
tables turned into integers (`gen_tables.py`), C kernels host-only, the assembly kernels renamed `Ens*`. Controls: the
four turns as kennel (rate, depth, voices, mix; normalised from the filter ranges as `op1_fx_param_q15` did, the
ranges as constants), fn + blue the input gain (word 5) with shift + fn + blue its fine (`"fine": true`, `"random":
false`); no latch. Kennel's `"stereo": true` is left out (coop's loader reads it as kennel's stereo layout). True
stereo at every position; one exact saving: a block with L == R and equal decimator histories copies the left
decimator's result. File 10,820 bytes, load 19,380 x 5 (e8: 9,736 bytes, load 8,992 once, scratch 10,400 a position). `tests/host/ensemble`: bit-identical to the upstream on the
host (C) and in bfin-elf-run (assembly), 12.8 k mean / 14.8 k max cycles a block in the simulator. Gate plan and the
scenario `tests/sim/det_fx_ensemble.txt`: `plugins/ensemble/README.md`. Device test: `docs/device-tests.md`
"ensemble 0.3".

## Port: freq_shift (kennel freq_shift 0.2, 2026-11-11) [C op1emu; I until the device test]

`plugins/freq_shift`: te-op1-cfw's frequency shifter / ring modulator after Mutable Instruments Warps (MIT,
`ports/fx/src/shift` at 5aa314b, the kennel plugin `ports/knl/freq_shift`), self-contained (`src/` the DSP and its
assembly, `op1/support.cc`, `LICENSE-MIT`). Contract, stereo and cost: `plugins/freq_shift/README.md`.
- **Controls** (the owner's layout): the four turns are kennel's knobs (shift, feedback, spread, mix), normalised from
  the filter type's ranges as kennel's `op1_fx_param_q15` did; kennel's blue page-2 gain is `fn_turn` blue word 5
  with `"fine": true` (shift + fn + blue its fine, `"random": false`); kennel's green page-2 mode (`ClickMode(word, 2)`)
  is the green click, steps `shift` / `ring`, word 6, saved, wrapping, randomised.
- **Removed from the kennel glue** (`common/knl_fx.h`): the shift byte read at 0x01DD7F78 (`knl::Fine`, now the core's
  fine), the range table read at 0x01DE5C50 (`op1_fx_param_q15`, now the constant ranges once a block), the instance
  in `op1_fx_scratch` (`.bss`, one per relocation, until e8 put it back in a position buffer: `coop_fx_scratch`), `op1_fx_page` / `op1_fx_knobs` / the screen reads, the input
  meter, `memset` / `<cstring>` in the DSP. No `"stereo"` flag (kennel's layout; a `coop_fx_t` is stereo by ABI). The
  screen (`shift.svg`) is not carried: effect screens aren't built.
- **Stereo:** a Hilbert pair per channel instead of upstream's one pair on (L + R) / 2 (guidelines §2.2: no mono
  collapse); an L == R block runs one pair. Host test: bit-identical to two upstream mono instances (L at shift +
  spread, R at shift - spread), and with L == R to upstream's stereo path (`make -C tests/host/freq_shift`); the
  assembly equals the host C in the GNU simulator (`make ... sim`).
- **Cost** (GNU simulator, cycles a block): 9,762 avg / 11,013 max with L == R, 14,383 / 15,868 with L != R
  (upstream's stereo call: 6,585 / 7,187). op1emu: below; device pending. File 10,308 bytes, load 14,168 (x5 = 70,840; e8: 10,152 bytes, load 9,664 once, scratch 4,640 a position).
- Gated in op1emu 2026-11-11 (below); scenario `tests/sim/det_fx_freq_shift.txt`.

## tape_drive (2026-11-11): the kennel tape saturation, stereo at every position

te-op1-cfw's kennel effect tape_drive 0.3, ported as `plugins/tape_drive` 0.4. `plugins/tape_drive/README.md` has
the contract, the cost plan and the gate plan.
- **Controls.** The turns are saturate, wobble, age (mirrored) and mix. fn + blue is the input gain (word 5,
  `"fine": true`, not randomised), with its fine on shift + fn + blue.
- **The DSP** (`src/`: te-op1-cfw `ports/fx/src/tape` with its assembly kernels) is copied unchanged, except for
  the include paths and one default member initialiser (it would have given the static instance a constructor).

Notes for other ports:
- **No `"stereo": true`.** A `coop_fx_t` is stereo by ABI, and the loader reads that kennel flag as kennel's
  `op1_fx_stereo_t` layout.
- **int16 DSP on the int32 bus.** The DSP runs on the bus's high halves, and the output keeps the input's low halves
  (`wet16 << 16 | in & 0xffff`). So the high half is bit-identical to upstream, and at mix 0 the output is the int32
  input exactly.
- **Knob ranges.** `op1_fx_param_q15` becomes the SDK's constant ranges with kennel's formula: four divisions a
  block.
- **Status.** Host test `tests/host/tape_drive`: bit-identical, on the host and in the simulator. Simulator cost:
  9,061 cycles a block (upstream: 7,026 stereo, 4,128 mono). The op1emu gate passed 2026-11-11 (below); the device test is
  pending (`docs/device-tests.md` "tape_drive 0.4").

## tape_echo (2026-11-11): the kennel tape echo, an e6 effect port

`plugins/tape_echo` is te-op1-cfw's fixed-point TAPE ECHO as the kennel plugin `ports/knl/tape_echo` 0.2 ran it
(5aa314b): a three-head tape delay at 22.05 kHz behind Clouds' halfband filters, wow and flutter after Mutable
Instruments Beads (MIT, `plugins/tape_echo/LICENSE-MIT`). Contract, mapping, cost: `plugins/tape_echo/README.md`.
- Controls: the four turns as kennel (time, feedback, age, mix); fn + blue gain (word 5, `"fine": true`, `"step"`
  1365 / `"fine_step"` 273: 0.5 / 0.1 dB a detent), fn + green sync (word 6, steps: `off` and kennel's tempo lock's
  11 divisions, 1/16T .. 1/2; the owner moved it off shift + blue, which is the core's fine step now), green click
  hold (latch bit 0), white click heads (steps, word 7). Sync ran at 120 BPM through 0.2; 0.3 follows the project
  tempo through the core's export `coop_tempo_bpm_q16` (e10, `docs/fx-abi.md` "Tempo",
  `docs/request-tempo-export-tape-echo.md`).
- The DSP is copied into the plugin (as rings): the stereo path only, its constexpr double tables as integer literals
  (`src/tape_echo_tables.h`, generated by `tests/host/tape_echo/gen_tables.cc`), the C kernels for host builds
  only. Host and simulator tests against the original are bit-identical (`tests/host/tape_echo`).
- Things other effect ports will meet: (1) a delay line's clear does not go in `init` (the audio interrupt at slots
  0-2): tape_echo clears 2,048 pairs a block for 17 blocks after a (re)start, the dry passing through; (2) GCC turns a
  struct zeroing (`k_ = Kernel()`) into a `memset` call, which the packer lists as an import (`imports _memset`)
  even with `-fno-tree-loop-distribute-patterns`: zero it with a loop of words; (3) two sources with the same stem
  (`tape_echo.cc`, `src/tape_echo.cc`) give one object name and a link error: rename one.
- 10,664 bytes packed, `.bss` 134,764; load size 143,652 x 5 = 718,260 bytes of heap 0 (e8: 10,160 bytes, load 9,132 once, `.bss` 20, the 134,784-byte state in each position buffer). GNU simulator 15,880 /
  16,637 cycles a block (avg / max); op1emu gate passed 2026-11-11 (below); device pending (`docs/device-tests.md` "tape_echo 0.1").

## wavefolder 0.1 (2026-11-11, a kennel effect port)

`plugins/wavefolder` (contract, cost and gate plan in its README): te-op1-cfw's FOLD (a sine wavefolder with
first-order ADAA, `ports/fx/src/fold` at 5aa314b) from the kennel plugin `wavefolder` 0.2. Turns fold, symmetry,
tone, mix as kennel; fn + blue the input gain (word 5, -6..+6 dB, `"fine": true` so shift + fn + blue is its fine,
`"random": false`). The upstream stereo path runs at every position; no `"stereo"` flag in plugin.json (a
`coop_fx_t` is stereo by ABI, and the loader would read the flag as kennel's `op1_fx_stereo_t`).
- Removed from the kennel wrapper: `knl::Fine` (the shift byte at 0x01DD7F78, rewriting stored words),
  `op1_fx_param_q15` (the range table at 0x01DE5C50; now the SDK's constant ranges, once a block and only when a
  word moved), `op1_fx_scratch` (one `Fold` in each relocation's `.bss`; e8: in the position buffer again, `coop_fx_scratch`), the page-2 press and the screen calls.
- coop additions: the int32 <-> int16 bus conversion in assembly (`src/bus_bfin.S`), a mix-0 bypass that leaves the
  bus words untouched, and an L == R shortcut (the mono kernels once while the channel states are equal:
  bit-identical to the stereo run).
- Host test `tests/host/wavefolder` (`make TE=<te-op1-cfw>/ports all sim`): bit-identical to the upstream driven as
  `fold_knl.cc` drove it, natively (C kernels) and in the GNU simulator (assembly). Simulator cost a block: 5,716
  avg / 6,962 max stereo (upstream `Process` alone 4,807); device estimate 9-15 k [I]. Packed 9,980 bytes, load size
  10,008 (x 5 = 50,040; e8: 9,716 bytes, load 9,116 once, scratch 960 a position). op1emu gate passed 2026-11-11 (below); device: pending. Packed 9,988 with the gain steps.

## cs_hall (2026-11-11): the hall reverb from te-op1-cfw (kennel cs_hall 0.1)

`plugins/cs_hall` (README: contract, glue, memory, cost plan, gate plan). The DSP is te-op1-cfw's `ports/fx/src/hall`
with its Blackfin kernels and Clouds' halfband path, copied into the folder; its `constexpr double` tables became the
integer literals they evaluated to. True stereo at every position (a `coop_fx_t` is stereo by ABI; kennel's
`"stereo": true` is not carried over: coop's loader would read it as kennel's `op1_fx_stereo_t` layout and refuse
the file). Controls: the four turns size / decay / damp / mix; fn + blue predelay, fn + green early, fn + white width,
each with its fine on shift + fn (words 5-7, saved); freeze on the orange click (latch bit 0). The 84 KB tank is
cleared in render, 4 KB a block (21 blocks dry), not in init (guidelines §2.3). Host test `tests/host/cs_hall`:
bit-identical to the upstream through kennel's glue, host C and the Blackfin build in the simulator (18-22 k cycles a
block, 26 k peak there). Load size 102,932 bytes (~515 KB for five relocations; e8: 17,060 bytes, load 16,216 once, the 86,752-byte state in each position buffer). No `format` field in the controls
schema yet, so predelay can't be shown in ms. op1emu gate passed 2026-11-11 (below); device test pending (`docs/device-tests.md` "cs_hall").

## cs_plate (2026-11-11): the plate reverb, a kennel effect port on e6

`plugins/cs_plate` (the contract and port notes are in its `README.md`). It is te-op1-cfw's Dattorro plate
(`ports/fx/src/plate`, 9ced415), true stereo at every position, from its unreleased kennel build
(`ports/knl/cs_plate`). The four turns are kennel's four knobs. fn + blue is size as 8 `steps`: the plate's 8 tank
lengths were quantised in kennel's glue, so guidelines §3.1 make them steps. It has 4 detents a step, no wrap and no
fine. fn + green is diffusion and fn + white is motion, both continuous with their fine. Freeze is a latch on the
orange click. Notes for the other effect ports:
- kennel's `"stereo": true` is not carried into plugin.json (the loader would take it for `op1_fx_stereo_t`).
- `constexpr double` table builders become integer literal tables, checked against the upstream build by the host test.
- A large state (here 76 KB) is not cleared in `init`. `init` arms a counter, and the renders clear 8 KB a block
  with the dry passing (2.2 k cycles a block in the GNU simulator, 10 blocks), then reset. Kennel's half-rate
  restart on a 5 ms pause (`op1::Cycles`) goes, since coop calls `init` at every restart.
- The turns' range units map to Q15 with kennel's `op1_fx_param_q15` formula and the SDK's constant ranges.
- Host test: `tests/host/cs_plate` (host: C both sides; GNU simulator: the plugin's assembly against upstream's C),
  bit-identical. Cost in the simulator: 17,456 cycles a block, of which the plate is 7,956 and the half-rate path
  ~7,500. The op1emu gate passed 2026-11-11 (below); the device run is pending.

## The nine effect ports merged and gated (2026-11-11)

bitcrusher, drive, ensemble, freq_shift, tape_drive, tape_echo, wavefolder, cs_hall and cs_plate are merged on dev
(each port's own section above; device tests pending in `docs/device-tests.md`, one entry each).

**The owner's decisions applied after the merge (2026-11-11):**
- Input gain in kennel's steps on every port with a gain (bitcrusher, drive, ensemble, freq_shift, tape_drive,
  wavefolder; tape_echo had it): `"step": 1365, "fine_step": 273` (0.5 dB / 0.1 dB a detent over the +-6 dB word).
  The four files grew by 8 bytes each (the two fields in the controls extension).
- freq_shift: a Hilbert pair per channel, approved (no L + R sum).
- The dry pass-through for 15-30 ms after a restart (cs_hall, cs_plate, tape_echo: the tank or tape clear) is accepted
  as it is; the device tests say to listen for it.
- cs_hall: width at every position, default full width, accepted. cs_hall / cs_plate: the tank's L + R input is the
  reverb's design (the wet is stereo from the tank taps, the dry stays stereo), a §2.2 exception, accepted.
- cs_hall predelay is to show in ms once the controls schema has a `format` field (noted in its README).

**Parked: cs_clouds and cs_clouds_delay** (branch `worktree-agent-a125e10b2d0409be0`, not merged). The owner parked
them for their cost: GNU simulator average 30 k / 37 k cycles a block, peaks 69 k / 80 k (over the 60 k a plugin may
cost).

**Sizes before e8** (packed / load / load x 5 relocations, bytes; e8 relocates each once and keeps the state in the position buffers: "e8" below has the new figures):

| Plugin | Packed | Load | x 5 |
|---|---|---|---|
| bitcrusher | 1,680 | 1,356 | 6,780 |
| drive | 9,616 | 9,948 | 49,740 |
| ensemble | 10,828 | 19,380 | 96,900 |
| freq_shift | 10,308 | 14,168 | 70,840 |
| tape_drive | 11,072 | 13,912 | 69,560 |
| tape_echo | 10,664 | 143,652 | 718,260 |
| wavefolder | 9,988 | 10,008 | 50,040 |
| cs_hall | 17,712 | 102,932 | 514,660 |
| cs_plate | 11,460 | 87,534 | 437,670 |

**op1emu gate** (e6 image from dev after the merge, release core; each port alone on a NAND; one run at a time on an
idle machine). Every port: `plugins seen 1 loaded 1 failed 0`, no fault, the chord through it at the synth FX 1
(`det_fx_select.txt`), the five positions with their declared controls (`det_fx_controls.txt`, chord and drum keys
through all five), the words kept and the latches cleared after a power cycle (`det_fx_reload.txt`), and each port's
own scenario where it has one. The words and figures per port are in its `docs/device-tests.md` entry. Cost, cycles a
block, average / peak, **emulator figures (the device is typically 10-35 % higher)**; from the `det_fx_controls.txt`
run (all five positions live), the synth-only `det_fx_select.txt` in brackets:

| Plugin | instrument FX 1 (`fx1_plugin`) | instrument FX 2 (`s2_instr`) | master FX 2 (`s2_master`) |
|---|---|---|---|
| bitcrusher | 6,446 / 7,415 (6,467 / 8,095) | 5,586 / 6,254 | 5,440 / 5,486 |
| drive | 7,615 / 10,484 (7,617 / 10,484) | 6,348 / 8,837 | 6,395 / 8,884 |
| ensemble | 13,725 / 15,176 (13,522 / 14,588) | 12,493 / 13,871 | 12,161 / 13,370 |
| freq_shift | 11,159 / 16,151 (10,561 / 13,428) | 9,776 / 14,129 | 8,859 / 12,211 |
| tape_drive | 10,931 / 12,207 (10,931 / 11,837) | 9,666 / 10,530 | 9,712 / 9,966 |
| tape_echo | 16,821 / 18,176 (16,778 / 18,312) | 15,632 / 16,447 | 15,581 / 16,140 |
| wavefolder | 5,786 / 7,305 (6,047 / 7,292) | 4,532 / 6,041 | 5,735 / 6,088 |
| cs_hall | 20,010 / 26,893 (20,016 / 21,780) | 18,763 / 25,644 | 18,800 / 20,252 |
| cs_plate | 19,181 / 21,187 (19,176 / 20,585) | 17,922 / 19,934 | 17,966 / 18,469 |

None is near 60 k; cs_hall's peak (26.9 k, size crossfades and randomised jumps) is the highest. Master FX 1 has no
cost slot of its own (the master runs the same render) [I].

**Found by the gate:**
- **The stock FX list is alphabetical with the plugins sorted in among the stock types** ("bitcrusher", "cs hall",
  "cs plate" before cwo; "drive", "ensemble", "freq shift" at row 2; "tape ...", "wavefolder" after spring). The e6
  scenarios pick the last row (`turn enc1 cw 96`), which only lands on a plugin named after "spring". The gate picked
  the first row with `ccw 96` and row 2 with `ccw 96` then `cw 16`; `det_fx_drive_select.txt`, `det_fx_ensemble.txt`,
  `det_fx_freq_shift.txt`, `det_fx_cs_hall.txt` and `det_fx_cs_plate.txt` now do that. The FX 2 list (coop's) lists
  plugins in number order, so `det_fx_controls.txt`'s FX 2 picks worked unchanged with one plugin on the NAND.
- Three port scenarios ended before their own events (their final `wait`, wall time, was too short):
  `det_fx_ensemble.txt` and `det_fx_freq_shift.txt` now wait 75 s, `det_fx_cs_plate.txt` 80 s.
- e6 loaded at most 8 plugin files and hung at boot above ~2.1 MB of plugin memory; both are fixed in e7 (next
  section).
- `det_chord.txt` is not exact run to run any more, for e5 and e6 alike (`docs/device-tests.md` "e6").

## e7 (2026-11-11): 32 plugin files, every file not loaded named, a plugin memory budget

The owner's decisions after the e6 gate: raise the file limit to 32 and report every file that does not load; find
why large plugin sets hang at boot, then add a load budget so the OP-1 always boots.

**The boot hang, found** [C op1emu]. rings + tape_echo + cs_hall + cs_plate (2.34 MB) on a fresh NAND, e6 image, with
op1emu's new `--dump-at-exit LO+LEN:PATH` (guest memory to a file and the PC / SP / FP / RETS logged at exit;
`tools/op1emu-patches/0004-dump-at-exit.patch`, applied by `tools/setup_op1emu.sh` after 0001-0003):
- The CPU sits at `0x0191995A`, `IDLE; JUMP.S self`, called from `0x01919B08`: the stock fatal handler (`0x01919AA8`).
  Its message buffer (`0x01BA138C`) reads `..\src\dsp\tape_c.cpp:62 data` with the backtrace `0x1a5425e 0x19d7bc8
  0x19f040a 0x19f0f08 0x1a9c290`. Nothing reaches the screen, so the last frame (the first-boot "side_b.aif 94 %")
  stays.
- `0x01A5425E` is in the tape cache constructor (`0x01A54168`, docs/tape-stereo.md): 24 nodes, each
  `MALLOC(0x80000)` (heap 0; 512 KiB with the stereo tape) whose null result is that assertion.
- heap 0 at the hang (descriptor at `0x100`, from `[0x01DFFC40]`): break `0x00FC9780`, 223,356 bytes above it, 7 free
  blocks of 1,019,808 bytes, the largest 524,288: a node takes a 0x80008-byte block. So heap 0 ran out.
- The break over the boot (`--watch-writes 0x10c`, the descriptor's break word): 0xE3BA0 when coop's plugin scan starts
  (2.64 s), 0x449740 after it (the plugins and the 1 MiB staging block), **0xC49748 after e4's `heap_probe`** (+8 MiB),
  then the tape's nodes: 15 fit in the 8 MiB block the probe left free, 7 from the break, one from the staging hole,
  the 24th fails at 2.81 s.
- **Why `heap_largest` said 8,388,608 every time**: the probe's binary search asks for 16 MiB (fails), then 8 MiB, which
  succeeds from the break; heap 0 never moves its break back, so the freed 8 MiB becomes a free block and every larger
  try fails. Any heap with 8 to 16 MiB left reports exactly 8 MiB, and the probe cost the tape a node of room (8 MiB
  holds 15 nodes, not 16).
- The same mechanism on every boot: the cache is built after the plugin scan on a fresh NAND (1.23 s) and on a booted
  one (0.81 s). The pristine NAND's first boot ends with 2,729,052 bytes of heap 0 free, the second boot with 3,053,204
  (op1emu, no plugin files, e6): the first boot makes the tape files and is the worst case. After the cache, the stock
  takes another ~0.3 MB of heap 0 at boot (both boots) and nothing more through a minute of playing.

**What e7 does** (`core/sdram/plugin_host.cc`):
- `MAX_FILES 32` (numbers 32..63). The scan reads the whole directory: a 33rd and later `.coop` file is counted
  (`skipped`), the first 8 of them named, and a `.coop` name of 40 characters or more is counted too (`badname`).
  `seen` = loaded + failed + disabled + skipped. The settings menu's disabled list holds 32 (`DIS_MAX`, was 16); the
  SysEx inventory lists up to 48 files (8 KB of text, was 16 files / 2 KB).
- **The budget: 1,536 KiB (1,572,864 bytes) of heap 0 for all plugins**, counted as the heap takes it: each block
  `(n + 15) & ~7` with its header; an effect = 5 relocations, an engine = its relocation + its per-voice state. Files
  load in directory order; one that would take the total over the budget is refused before anything is allocated:
  `over the plugin memory budget`. Why 1.5 MiB: the first boot leaves 2.6 MiB free with no plugins; 1.5 MiB keeps
  ~1.1 MiB free after the boot, for what coop allocates later (an FX 2 delay / cwo line 173 KiB each, spring tanks
  57 KiB, the master's grid tank 264 KiB: ~0.75 MiB at most), the USB disk heap (96 KiB) and unknown stock use. A booted
  NAND has 0.3 MiB more. [I: the device's heap use is assumed to match op1emu's.]
- **A second check, against the heap itself**, before a plugin's blocks are taken: heap 0 (read in place) must still
  hold the tape's 24 nodes **plus one spare** (node size read from the stock instruction at `0x01A54172`) and 512 KiB
  more, counting the plugin's blocks as taken off the break (an engine with the largest voice state, 48 KiB), or the
  plugin is refused: `not enough memory left for the tape`. The first version checked after allocating and freed the
  refused plugin: op1emu still hung, because a freed block never goes back above the break and the 24th node did not
  fit (gate below). With the budget it does not trigger in op1emu; it is there for a device whose stock uses more heap
  before the scan (many files on the NAND) [I].
- `heap_probe` is gone. The stats read heap 0 in place: `heap_largest`, `heap_free`, `heap_top` (above the break), on
  the `plugins` line, at the time the stats are written.
- Test switch `--set-word g_coop_plug_budget=N` (another budget; 0 = 1,536 KiB) to exercise the heap check.

**Stats** (after the `plugins` line, which gains `skipped` and `over_budget`):
```
plugmem budget 1572864 used <bytes> over_budget N heap_short N skipped N badname N tape_node 524288 heap_free_boot <bytes>
plugfile <file> <failed|disabled|skipped> needs <bytes>: <reason>      one per file not loaded
plugfile unnamed_skipped N                                             files past the 8 named ones
```
**Inventory** (docs/sysex.md): a refused or skipped file is `failed` (the librarian's word for not loaded) with the
reason, e.g. `over the plugin memory budget (needs 702 KB, 457 KB of 1536 KB left)`, `more than 32 plugin files`.

**Gate** (op1emu, one run at a time; figures in `docs/device-tests.md` "e7") [C op1emu]:
- The 2.34 MB set that hung on e6 boots: rings and cs_plate load, tape_echo and cs_hall `over the plugin memory budget`.
- The 11-file set (nine ports, rings, saw) boots on a fresh NAND and again on its second boot: 9 load (saw,
  tape_drive, bitcrusher, ensemble, rings, cs_plate, drive, wavefolder, freq_shift, 1,451,544 bytes), tape_echo and
  cs_hall are over budget; ~1.26 MB of heap 0 is left at the end of the first boot, ~1.59 MB on the second.
- With the budget switched off (`g_coop_plug_budget=16777216`) the heap check alone keeps it booting: 8 load,
  wavefolder, cs_hall and freq_shift `not enough memory left for the tape`, 0.67 MB left.
- Without e4's probe, the 2.34 MB set itself would fit (all four load with the budget off, 0.39 MB left), and the e6
  image boots it on the NAND's second boot (the first boot has 0.3 MB less): the probe's 8 MiB and the first-boot
  tape files were what tipped that set over.
- Regression: pristine `det_chord.txt` e7 vs e6 within the known run-to-run spread (one build identical over 3.2 M
  frames), `det_fx_controls.txt` / `det_fx_reload.txt` and saw `det_eng_controls.txt` as e6.

## e8 (2026-11-11): the position buffers, an effect relocated once

The owner's decision after e7 (the budget refused tape_echo and cs_hall, the e6 hang was the stock tape cache running
out of heap 0): **kennel's model**. The firmware owns one working buffer per FX position; the effect active at a
position works in it; an effect file is relocated once; an effect restarts (re-initialises, nothing preserved)
whenever it is selected at a position. Kennel's reference: te-op1-cfw `ports/knl/common/knl_fx.h` (a 176,460-byte
`op1_fx_scratch(pos)` per position, "re-initialised in init and never assumed preserved"). The nine ports came from that
pattern and had moved their state into `.bss` (one copy per relocation, five relocations); e8 puts it back.

**ABI** (`sdk/coop_plugin.h` "e8", `docs/fx-abi.md` "Memory"):
- plugin.json `"scratch": N` (bytes, 1 .. `COOP_FX_SCRATCH_MAX` = 180,224). pack.py sets `KN_FLAG_SCRATCH` (0x20, a new
  header flag) and extension 7 (u32 N), refuses N out of range, a non-effect, and a file that imports `coop_fx_scratch`
  without declaring it; it compiles the sources with `-DCOOP_FX_SCRATCH_BYTES=N` so a port static_asserts its state
  fits. `tools/plugin/reloc.py` and `core/sdram/plugin_load.cc` check flag and extension together.
- `void *coop_fx_scratch(int slot, uint32_t *bytes)`: a core export (`sdk/coop_exports.cc`, entry 14), valid from init
  and render: the slot's buffer (32-byte aligned; `*bytes` = its size, at least N), 0 for a slot outside 0..4 or
  before the buffers exist. The address is fixed for the session; the ports keep it per slot from init.
- `init(slot)` is the restart: the core already calls it whenever the effect is selected at a position (positions 0-2 on
  the first block after a selection or sound change, slots 3-4 from the main loop when the FX 2 choice changes), so
  nothing new is called. It resets every field of the state (the buffer holds the previous effect's bytes) and stays
  cheap: tape_echo, cs_hall and cs_plate still clear their tanks over the next renders while the dry signal passes.
  cs_hall now clears on every (re)start (before e8 it skipped a tank the loader had zeroed): the first selection
  also passes ~30 ms dry.
- **Backward compatible**: a file without the flag (stereo_delay, test_fx, the probes) loads as before: five
  relocations, its state in `.bss`, the e7 budget at five times its load size. The engines (saw, rings) are not
  touched. **A core before e8 refuses a scratch file** at `kn_parse`: "unknown plugin flags" (as e6 did with
  `KN_FLAG_PAGE2` for cores before it) [C: the e7 flag mask in `tests/tools/test_pack_scratch.py`; I on a device].

**Core** (`core/sdram/plugin_host.cc`):
- A scratch file is relocated once; `g_plug[n].inst[0..4]` are the same object. It waits in `pend` (not selectable)
  until the buffers exist.
- **The buffers**: one heap-0 block of 5 x E (+ 32 for the alignment), zeroed, taken at the end of the boot scan, before
  the staging block is freed (so it comes from the break and does not split the staging hole the tape's nodes use) and
  so before the stock tape's cache; only when a scratch file loaded. E = the largest declaration among the scratch
  files that loaded, 32-byte rounded: with the nine ports, tape_echo's 134,784 (5 x 134,784 = 673,920; the block
  673,960). Sized at boot rather than fixed, because a set of small effects then costs almost nothing (bitcrusher
  alone: 5 x 32 bytes) and the full set fits the budget with rings (kennel's 176,460 x 5 = 882 KB plus rings' 666 KB
  would not). The ceiling `COOP_FX_SCRATCH_MAX` (176 KiB) keeps any kennel effect core portable. Then every waiting
  file is published. If heap 0 cannot give the block after all (the scan's heap check said it could: a heap read gone
  wrong), every scratch file is refused with "no memory for the effect buffers" and its image freed.
- **The budget counts the buffers once**: a scratch file costs its image block plus what it grows the buffer block by
  (`fxbuf_cost(new max) - fxbuf_cost(old max)`); the e7 heap check (`heap_room_ok`, before allocating, blocks counted off the break) adds the buffers still to be taken
  to every file's check, scratch or not, so the tape's 24 nodes and 512 KiB stay free. `needs` in `plugfile` lines and
  the inventory is that charge.
- Same effect at two positions: two buffers, two states (positions 0, 1, 2, 3, 4 each have their own). Switching effects
  at a position: the new effect's init resets the buffer for itself; selecting the old one again inits it again. A
  stock effect at a position does not use the buffer. Slot 2's init runs on the main loop while the audio interrupt
  renders the other positions; the ports keep nothing shared that init writes (block buffers are in the state too).
- Checked and unchanged: the latches (`g_fx_latch[pos]`, cleared at every init), the per-position controls (e6), the
  stats `fxctl` and cost lines (per position, not per instance), `g_cur[]` (which plugin each position initialised
  last: it is what triggers the restart), the screens (the stock filter page), `g_plug[n].fx = 0` when an init fails
  (one image: the effect is dropped at every position, as before when any instance's init failed).
- Refusals: "effect buffer larger than this core gives (repack)" (N over `COOP_FX_SCRATCH_MAX`), "calls coop_fx_scratch
  without the scratch flag (repack)", "no memory for the effect buffers", as e7's in the stats and the inventory.
- Build tag `e8`.

**Stats**: the `plugmem` line gains `scratch_files S fxbuf E fxbuf_mem M fxbuf_short K` (scratch effects loaded, each
position buffer's bytes, the buffers' heap block, 1 when heap 0 could not give it).

**The nine ports** (each README's memory line): the state struct moved into the slot's buffer (`Instance* g_inst[5]` in
`.bss`, 20 bytes; cs_plate a `Slot` with the clear counter outside the cleared plate); init binds the slot and resets
the state; render works on the slot's state. Host tests (`tests/host/<id>`) link `tests/host/fx_scratch_host.cc`: five
buffers of the declared size filled with random bytes, so an init that relied on zeroed memory fails the bit-exact
comparison (checked: bitcrusher without its `Init()` mismatches 853,221 samples), and `coop_fx_scratch_check` (the
effect at slots 0 and 3 interleaved on different signals must give slot 0 the output it gives alone; a restart on a
dirtied buffer must give it again). Harness changes: freq_shift renders at slot 0 only and initialises slot 4 before its
mix-0 check (it had rendered slots 0 / 2 / 4 from one state); ensemble's random re-init uses the rendered slot;
cs_hall's reference passes its 21 clear blocks after every restart (the plugin clears always now) and initialises the
slot it renders (2).

| Plugin | Packed | Load (once) | `.bss` | Image block | `"scratch"` | Before e8: load x 5 |
|---|---|---|---|---|---|---|
| bitcrusher | 1,860 | 1,476 | 20 | 1,536 | 32 | 6,780 |
| drive | 9,464 | 8,480 | 20 | 8,536 | 1,600 | 49,740 |
| ensemble | 9,736 | 8,992 | 20 | 9,048 | 10,400 | 96,900 |
| freq_shift | 10,152 | 9,664 | 20 | 9,720 | 4,640 | 70,840 |
| tape_drive | 11,084 | 10,628 | 20 | 10,688 | 3,392 | 69,560 |
| tape_echo | 10,160 | 9,132 | 20 | 9,192 | 134,784 | 718,260 |
| wavefolder | 9,716 | 9,116 | 20 | 9,176 | 960 | 50,040 |
| cs_hall | 17,060 | 16,216 | 20 | 16,272 | 86,752 | 514,660 |
| cs_plate | 10,940 | 10,064 | 20 | 10,120 | 77,664 | 437,670 |
| **nine** | | | | **84,288** | buffers **673,960** | **2,014,450** |

All nine with the buffers: **758,248 bytes** of heap 0 (was 2,014,450 plus block headers, which the 1,536 KiB budget
could not hold). With rings (666,064) and saw (2,320 + its voice state) the owner's 11-file set takes 1,426,632 bytes of the
1,572,864 budget [C op1emu: `plugmem ... used 1426632`, all 11 loaded, `heap_short 0`; on e7 the same set loaded 9 (1,451,544) and with the budget off the heap check refused three]. Gate results: `docs/device-tests.md` "e8".

New sim scenarios: `tests/sim/det_fx_two_pos.txt` (one plugin at synth FX 1, instrument FX 2 and master FX 2 at once;
`det_fx_two_pos_first.txt` for a plugin on the first row of the FX list) and `tests/sim/det_fx_switch.txt` (cs_hall /
tape_echo switched at synth FX 1 and at instrument FX 2: one init per selection). Gate: `docs/device-tests.md` "e8".

## e9 (2026-11-11): effect screens

The owner's decision after e8: effect plugins get real screens, and the nine kennel effect ports get their kennel art
and animation back. Built and gated in op1emu; the device test is pending (`docs/device-tests.md` "e9").

**The hook** (`core/sdram/engine_screen.cc`, `engine_screen.S`; the engines' E2 path, extended):
- Every plugin effect runs as the stock filter type, whose page is screen id 0x0B (`ScreenId::for_fx(5)`). For each
  effect with a screen, coop builds an object of the iter screen class with id 0x0B (`SCREEN_CTOR`, the table entry put
  back), a copy of iter's vtable with update / init pointed at coop's wrappers, and loads the SVG from the plugin file
  (`../../plugins/<file>`, as for engines). Built on the Gfx thread on the first frame after the whole boot scan
  (`g_plugins_scan_done`, new: set after the position buffers are taken), once the stock filter screen has its document.
- `ScreenId::for_fx`'s case 5 (jump-table word `0x018F7FF8`, stock `0x01A3BF26`, kennel 3.1 `make_firmware.py`
  DATA_PATCHES; checked against the stock word by `tools/l1_stereo_insert.py`) goes to `coop_fx_screen_case5`, which
  calls `coop_fx_screen_select`: table slot 0x0B gets the shown effect's object, or the stock filter screen. The same
  select runs every frame before the stock update (`coop_screens_frame`), so a lift / drop or a position change that
  posts no new id still swaps; E2's frame fix resets the document that left the table.
- **Which effect is shown**: the effect page's position byte (`0x01DF4E3C`: 0 synth, 1 drum, 3 master) and FX 2's focus
  there (`coop_fx2_focused`). FX 2 in focus: slot 3 / 4 and the plugin FX 2 holds; else FX 1: slot 0 / 1 / 2, a plugin
  when the position's type is the filter and its selector word names one. A plugin without a screen, a stock type, or
  a screen that was not built: the stock page, as before e9.
- **FX 2**: a plugin with a screen in focus gets the filter id as its page (`coop_fx2_post_screen` posts `for_fx(5)`, the
  pop hook rewrites an effect-page id to it, `coop_fx2view.cc`); the stock "FX OFF" overlay follows FX 2's on / off state
  there, as for stock types; coop's own FX 2 page is drawn only for a plugin without a screen. The core's name / value
  popup and the pending-pick name draw over a plugin's screen as over the stock pages.

**The ABI** (`sdk/coop_plugin.h` "e9", additive, API 1):
```c
#define COOP_FX_F_SCREEN 0x1u                 /* coop_fx_t.flags: coop_fx_t.screen is present */
typedef struct coop_fx_t { uint32_t magic, api, flags; int (*init)(int); void (*render)(...);
                           const struct coop_fx_screen_t *screen; } coop_fx_t;   /* screen read only with the flag */
typedef struct coop_fx_view_t {
    int32_t slot;            /* 0..4, the position shown */
    int16_t knobs[4];        /* 0..32767 as the stock pages see them: FX 1 read_fx_param (LFO included), FX 2 its Q15 */
    int16_t words[3];        /* params[5..7] as render gets them */
    uint16_t latches;        /* params[8] */
    int32_t mods;            /* bit 0 shift, bit 1 fn */
    const volatile void *state; uint32_t state_bytes;   /* the position buffer (scratch effects), read only */
    int32_t live;            /* the effect has been initialised at slot since it was selected there */
    int32_t reserved[4];
} coop_fx_view_t;
typedef struct coop_fx_screen_t { void (*init)(void *scr); void (*update)(void *scr, int dt, const coop_fx_view_t *v); } coop_fx_screen_t;
```
- The core fills the view on the GUI thread every frame (`engine_screen.cc view_fill`, `plugin_host.cc
  coop_fx_view_core`). FX 1's knobs come from `read_fx_param(0x01DF4E38, pos)` normalised with the filter type's ranges
  (kennel's `op1_fx_knobs_live`, so the LFO's movement shows; the float bits are converted without float code); FX 2's
  are the slot's Q15 knobs. The words are clamped to the declared controls as the render gets them (FX 1 the shown
  sound's stored words, FX 2 the slot record). live = the position initialised this plugin last (`g_cur`), or FX 2
  built and initialised it.
- The screen draws with the E2 exports (`sdk/coop_screen.h`): **no new export**. `sdk/coop_fx_screen.h` (new, header
  only) is te-op1-cfw's `fx_screen.h` / `screen_anim.h` on those exports, so a kennel screen ports line for line
  (`Find`, `FindAll`, `SetMatrix`, `ShowOne`, `Steps`, `FrameClock`, `PhaseStep`, `SinQ15`, `Published<T>`).
- **Display data** (the e9 path): what the DSP publishes for the screen lives in the effect's own state in its position
  buffer: a small struct of whole 32-bit words written once a block after the DSP ran (one store each), initialised in
  init, read by the screen through `view->state` only while `view->live` (`coop_scr::Published<T>(view)`); never DSP
  working state (guidelines §5.3). Chosen over a core-owned display block because it needs no export, so such a file
  still loads on a pre-e9 core. Users: bitcrusher and freq_shift (the input level), tape_echo (the time word in force,
  the sync division in force, the 96th-note length at the tempo).
- **Compatibility, decided: a core before e9 safely ignores a screen.** The flag is in the entry object, which an older
  core never reads (it checks magic, api and the two callbacks), and the screen uses only E2 exports: the file loads
  there and plays with the stock filter page. The header flags are unchanged (e6's page-2 and e8's scratch bits: the
  port files still need e8 for the position buffers). An e9 core refuses a coop_fx_t flag it does not know ("effect
  flags not supported yet"), a screen object or callback outside the plugin, and a screen without its SVG.
- **pack.py**: an effect's `"screen"` and `COOP_FX_F_SCREEN` go together, `coop_fx_t.screen` must be relocated to the
  screen symbol, unknown coop_fx_t flags are refused, and an effect's SVG is at most 16,384 bytes (guidelines §5.3:
  about 8 KiB of art). Tests: `tests/tools/test_pack_fx_screen.py`; host stubs of the screen calls for the port tests:
  `tests/host/screen_host.cc`.
- `coop_fx_t` grew a member: every effect file is 4 bytes larger (stereo_delay and test_fx too: they no longer pack
  byte-identically to e8; nothing else changes for them).

**Memory.**
- Heap 0, in the e7 budget, once: the screen code is in the image (relocated once since e8), and the screen object coop
  builds (`struct escr`, a 248-byte heap-0 block) is charged at load for every file with a screen (engines too, since
  e9).
- The SVG is not in heap 0: the stock loader parses it into R246's TE heap (TLSF, 8.25 MB at `0x0106B7CC`), where the
  stock pages' documents live. The stats show `te_used` / `te_max` (TLSF's own counters, its signature checked:
  `te_sig 710539865` = 0x2A59FA59 [C op1emu]) and `fscr_te`, what the effect screens' SVGs took. A screen whose SVG
  would leave the TE heap under 1 MiB + 64 KiB is not built (`fscr_skipped`; the effect keeps the stock page). op1emu:
  ~4.7 MB of the 8.25 MB in use after boot; bitcrusher's SVG took 15,744 bytes.
  **For the owner:** the budget (heap 0) does not charge the SVG, because the SVG never comes from heap 0; the TE heap
  has its own guard and its own figures. (Kennel 3.1.4 added 1.5 MB of heap 0 to the TE heap when it ran low.)
- Per port, e9 adds 1,292-3,560 bytes of image and the 248-byte screen object (table below). On the device the owner's
  15-file set used 1,572,304 of 1,572,864 bytes: with e9's ~22 KB more for the nine ports that set will have one file
  refused (named in the stats and the inventory) unless something is removed.

**The nine ports** (each README's "Screen (e9)" section has the parts table and what changed from kennel's screen):

| Plugin | Version | Packed e8 -> e9 | Load e8 -> e9 (+) | SVG e9 (kennel's) | Display words |
|---|---|---|---|---|---|
| bitcrusher | 0.2 | 1,864 -> 12,292 | 1,480 -> 3,640 (+2,160) | 6,995 (29,389) | input level |
| drive | 0.2 | 9,468 -> 19,516 | 8,484 -> 9,972 (+1,488) | 7,567 (18,132) | none |
| ensemble | 0.4 | 9,740 -> 19,928 | 8,996 -> 11,300 (+2,304) | 6,415 (11,306) | none |
| freq_shift | 0.2 | 10,156 -> 23,396 | 9,668 -> 13,228 (+3,560) | 7,711 (16,570) | input level |
| tape_drive | 0.5 | 11,088 -> 22,384 | 10,632 -> 12,864 (+2,232) | 7,815 (15,111) | none |
| tape_echo | 0.2 | 10,164 -> 23,616 | 9,136 -> 12,604 (+3,468) | 8,118 (26,607) | time, division, 96th |
| wavefolder | 0.2 | 9,720 -> 14,304 | 9,120 -> 10,412 (+1,292) | 2,579 (16,386) | none |
| cs_hall | 0.2 | 17,064 -> 23,184 | 16,220 -> 17,616 (+1,396) | 3,927 (4,047) | none |
| cs_plate | 0.2 | 10,944 -> 19,332 | 10,068 -> 12,304 (+2,236) | 4,507 (4,861) | none |

("e8" is the e8 file rebuilt with the 6-member coop_fx_t: the e8 table + 4 bytes.) Audio: every port's host test
(`tests/host/<id>`, host and GNU simulator) is still bit-identical. The published words cost cycles: bitcrusher's and
freq_shift's meters (~0.3 k / ~0.7 k a block in the simulator), tape_echo's ~60.

**Conventions the ports follow** (coop's, not kennel's; the open points for the owner are in each README):
- Kennel's page 2 (a press flipped an encoder to its second word) is gone since e6: the screens show **the fn layer
  while fn is held** (the gain bracket, the fn controls' marks) and dim what the plain turns own. Latches (hold, freeze)
  show from `view->latches`; steps clicks (freq_shift's mode, tape_echo's heads) are always drawn by the art.
- **Readout glyphs are dropped** (kennel's dB / division / pattern numbers, 4-16 KB each): the core's popup names the
  value on every turn and click. It shows continuous values in percent; dB / ms need a `format` field in the controls
  schema (not built).
- Large repeated sets are drawn by the code with raster lines (`coop_scr_line`): bitcrusher's clock row, tape_echo's
  beat ticks, wavefolder's wave, drive's diode fill. Their coordinates are the SVG's units [C op1emu, bitcrusher].
- Coop's brights (blue 698EFF, green 00ED95, white FFFFFF, orange FF3A5D), one body tone 38354D, pencil DFD9FF; a part
  an encoder moves (its fn layer included) in that encoder's colour; kennel's polygons / ellipses as polylines or paths.

**Stats**: the `plugins` line gains `fscr_built fscr_failed fscr_skipped fscr_swaps fscr_updates fscr_te te_used te_max
te_sig`. Build tag `e9`. Scenarios: `tests/sim/det_fx_screen.txt` (FX 1, fn, FX 2, lift, drum, synth, master),
`det_fx_screen_reload.txt` (after a power cycle), `det_fx_screen_switch.txt` (five effects in turn at synth FX 1, the
11-file set), `det_fx_screen_others.txt` (the other five ports in turn at synth FX 1, each with fn held). Gate:
`docs/device-tests.md` "e9".

**Gate, the 11-file set** (the nine e9 ports + rings + saw, fresh NAND, op1emu 2026-11-11) [C op1emu]:
- `plugins seen 11 loaded 11 failed 0 ... over_budget 0`, `fscr_built 9 fscr_failed 0 fscr_skipped 0`, no fault in
  either run.
- **Budget: `plugmem budget 1572864 used 1450224`** (122,640 bytes left; e8's 11-file set ~1.43 MB), `scratch_files 9
  fxbuf 134784 fxbuf_mem 673960 fxbuf_short 0`, `heap_free_boot 14280420`; end of run `heap_largest 1166164 heap_free
  1263988` (e8: 1185388 / 1287100).
- **TE heap**: the nine SVGs took `fscr_te 118896`; `te_used 4667560 te_max 5107504` (`det_fx_screen_switch.txt`),
  `te_used 4739232 te_max 5107504` (`det_fx_screen_others.txt`) of the 8.25 MB: ~3.4 MB to spare, the 1 MiB + 64 KiB
  guard far off.
- Screens: every port showed its own screen when picked, the stock pages for stock types (cwo's cow), the stock "FX OFF"
  overlay over drive's screen before FX 1 was switched on, and the fn layer (the gain bracket, the plain parts dimmed)
  while fn was held. `det_fx_screen_switch.txt`: `fscr_swaps 25 fscr_updates 3890`; `det_fx_screen_others.txt`:
  `fscr_swaps 58 fscr_updates 5577`.
- Pristine `det_chord.txt`, e9 vs e8: one e9 run and one e8 run **identical over 2,159,572 frames** (onset frame
  1,395,120 in both; rms 154.7 / 118.7, width 0.2339, as e8's gate). Other runs of either image start the chord at
  another frame (1,395,122, 1,395,130) and differ from it by up to ~3,400 LSB after `--align 200` with equal levels: the
  run-to-run spread is wider than e8's notes say (it is not a one-block shift every time), but the same for both images.

## e11 (2026-11-20): the plugin memory budget raised to 1,728 KiB

The owner's request after the 13-file catalogue set ran out of budget on e10 (fickle refused at boot): shrink fickle
and petri to tape_echo's buffer size (their 0.2, below) and raise the budget as far as is safe. Built and gated in
op1emu; the device test is pending (`docs/device-tests.md` "e11").

**What changed** (`core/sdram/plugin_host.cc`): `PLUG_BUDGET_DEFAULT` is 1,728 KiB (1,769,472 bytes), was 1,536 KiB
(1,572,864). Nothing else: the charging rules (e7, e8, e9), the second guard (`heap_room_ok`: the tape's 24 nodes, one
spare and 512 KiB) and the stats are e10's. The stats `plugmem budget` and the inventory's reason text (`... KB of 1728
KB left`) follow the constant [C: the e10 and e11 cores differ in six immediates and the build tag, by disassembly].
Build tag `e11`.

**Why this number.** e7's reasoning, with its three inputs measured again (op1emu, e10 / e11 cores, the first boot of
a fresh NAND: the worst case, it has 0.32 MB less than any later boot):
- **Free after the boot with no plugin files: 2,729,484 bytes** (`heap_largest 2729052`), as e7 [C op1emu].
- **What coop takes after the boot: 742,024 bytes at most** [C op1emu, `tests/sim/det_heap_late.txt`: every type put
  at both FX 2 slots, `tanks 118 tank_short 0`, `heap_free 1987460`]. It is the two FX 2 slots' objects (1,024 each),
  delay / cwo lines (176,460 each), spring tanks (58,272 + 16 each) and the master's grid tank (270,400 + 16), each
  taken once and kept: e7's "~0.75 MiB". **Every one of them may fail** [C in the code]: the pick is refused
  (`coop_slot2_set` returns 0) or the object keeps the stock's shared tank (`tank_short`); none is needed to boot.
- **What the stock takes after the boot: nothing seen** [C op1emu, the same run: the eight synth sounds and the eight
  drum kits with notes, a tape recording played back, a tape lift dropped into the synth, the drum and the tape: the
  free figure is 2,729,484 - 742,024 to the byte]. e7 set 96 KiB aside for the stock's USB disk heap: it is taken
  during the boot (its base word `0x018C1EA8` holds `0x00104030` at the end of a run that never touched USB) and so
  is already inside the 2,729,484 [C op1emu]. [I: what the sampler's own recording, the album, the radio and disk
  mode do was not run; the sampler drops' success was not checked on the screen.]
- So with the budget full, the first boot ends with about 2,729,484 - 1,769,472 - 22 KB (blocks the budget does not
  count: the engines' control tables, alignment) = ~0.94 MB free, and with every late allocation of coop's taken,
  **~0.2 MB is left for what the stock was not seen to take**; any later boot has 0.32 MB more. Measured with the
  budget 99.7 % full (below): 201,012 bytes free, the largest block 167,220.
- Not higher, because that last figure is the only margin for the unknown: at 1,792 KiB it would be ~135 KB, at
  1,856 KiB ~70 KB. Not lower, because e7's 1,536 KiB kept ~0.4 MB for it, 96 KiB of that for a USB heap that turned
  out to be taken already. The second guard does not come into it: it starts refusing at about 2.6 MB on a first boot.
- [I] All of it assumes the device's heap 0 matches op1emu's, as e7 did. A device whose stock holds more of heap 0
  before the scan is covered by the second guard; one that takes more after the boot has the ~0.2 MB (0.5 MB after
  the first boot). The owner's stats file gives the device's own figures (`heap_free`, `heap_largest` on the `plugins`
  line): asked for in the device test.

**fickle 0.2 and petri 0.2** (their READMEs; they need e10, not e11): both now declare no more than tape_echo's
134,784 bytes (fickle 134,784, was 171,936: the loop buffer 15,288 pairs, was 24,576; petri 134,752, was 150,624:
the record a ring of 30,048 frames, was 32,768, and the space's slide 1,024 entries), so neither grows the five
position buffers and each costs the budget its image and screen object (~26-27 KB).

| Set (op1emu, fresh NAND) | Core | `plugmem` |
|---|---|---|
| the 13 catalogue files (the nine ports, rings, saw, fickle 0.2, petri 0.2) | e10 | `budget 1572864 used 1502128`: all 13 load, 70,736 bytes left |
| the same | e11 | `budget 1769472 used 1502128`: 267,344 bytes left |
| the same with fickle 0.1 and petri 0.1 (computed: the buffers at 171,936, +185,760) | e10 | ~1,687,900: over by ~115 KB, fickle refused (what the owner's device showed) |

**Gate** (op1emu, one run at a time; `docs/device-tests.md` "e11" and "fickle 0.2 / petri 0.2") [C op1emu]:
- e11 with the 13 files: first and second boot, 13 loaded, `over_budget 0 heap_short 0`; end of run
  `heap_largest 1111444 heap_free 1205596` (first), `1444172 / 1535772` (second). The same on e10, to the byte.
- **The budget full**: the 13 files and two test engines of 204,804 and 57,348 bytes of `.bss` (`used 1764688` of
  1,769,472), fresh NAND, `det_heap_late.txt`: boots (the tape's 24 nodes fit: no `tape_c.cpp:62` halt), all 15 load,
  `heap_short 0`, every late allocation given (`tanks 118 tank_short 0`), 210 s of audio, no fault; end
  `heap_largest 167220 heap_free 201012`. Its second boot: `heap_largest 1181468 heap_free 1272180`.
- Pristine `det_chord.txt`, e11 vs e10: identical over 2,263,660 frames.

New scenarios: `tests/sim/det_heap_late.txt` (above), `det_fx_fickle.txt`, `det_fx_petri.txt` (each plugin alone at
every position with its latches and fn layers).

## e12 (2026-11-20): plugin memory out of heap 0, four position buffers, the clipboard shares region B

The owner's three decisions after e11 and the efficiency audit (`docs/efficiency-audit.md` findings 1, 7, 12): move
all plugin memory out of the stock heap 0 into coop's own spare SDRAM; stop charging five position buffers at the
largest effect's size; shrink the stereo clipboard to a floor and give the rest to plugins ("it's very uncommon to
lift more than 8 bars of tape at a time"). Built and gated in op1emu; the device test is pending
(`docs/device-tests.md` "e12"). Existing `.coop` files load unchanged (no repack; the file format, the ABI and the
exports are e10's).

### The memory map as built [C in the code and the ELF; the addresses' status below]

| Range | Bytes | What |
|---|---|---|
| `0x02800000..0x02980000` | 1,572,864 (1.5 MiB) | **the clipboard's floor**: the right channel of lifted tape, 786,432 samples = 17.8 s (8 bars of 4/4 at 108 BPM or faster). Its first MiB doubles as the boot scan's file staging block (the clipboard is empty during the boot). Never the arena's. |
| `0x02980000..0x02C00000` | 2,621,440 (2.5 MiB) | **arena range B**, filled downwards from `0x02C00000`, only when range A cannot hold a block. What the boot scan did not take stays the clipboard's: its pool is `0x02800000` up to the arena's lowest block. |
| `0x02C00000..0x02CC127C` | 791,164 | the core's image (e12: text 181,078, data 396, bss 610,588; `___image_end = 0x02CC127C`) |
| `0x02CC127C..0x02CE0000` | 126,340 | room for the core to grow; `coop_cb.ld` asserts the image ends at or below `0x02CE0000`, and the arena checks it again at run time |
| `0x02CE0000..0x03000000` | 3,276,800 (3.125 MiB) | **arena range A**, filled first, upwards |

`core/include/coop_arena.h`, `core/sdram/coop_arena.cc`. One bump arena over the two ranges: blocks are 32-byte
aligned and sized, zeroed when taken, never freed, each checked to lie inside its range before it is handed out; a
file that fails after its blocks were taken gives them back by a reset to a mark. Every take is on the main thread
during the boot scan; at its end the arena is **sealed** (nothing can be taken afterwards) and the clipboard's pool
size is fixed for the session. A block is never split across the two ranges.

**The plugin memory budget is the arena: 5,898,240 bytes (5,760 KiB).** That is the one number, what the site's bar
shows as 100 %. It is reached with the clipboard at its floor. A set that fits range A (3,276,800 bytes with all its
position buffers; the 13 catalogue files take 1,385,344) leaves the clipboard all 4 MiB (47.5 s).

What comes from the arena: the plugin images (code, data, `.bss`, call stubs), the engines' voice state, the screen
objects (`engine_screen.cc struct escr`, taken at load now, filled on the Gfx thread later), the control tables
(`engine_ui.cc struct ctls`; heap 0 and uncounted until e11), the position buffers. **What the boot scan takes from
heap 0: nothing**, not even the staging block. So the e7 budget's reason (the stock tape cache's 24 nodes) is gone for
plugins: `heap_room_ok`, `HEAP_RESERVE` and the reason "not enough memory left for the tape" are removed, and a plugin
set can no longer cause the e6 boot hang. What coop still takes from heap 0 is what a boot without plugins takes
(the FX twins' objects, lines and tanks, e11's 742,024 bytes at most, each of which may fail harmlessly) and needs
no guard. Heap 0 is still read in place for the stats (`heap_free_boot`, `heap_free`, `heap_largest`).

### Evidence that the ranges are free and usable

- **The stock never writes them** [C op1emu]: `--watch-writes 0x027ffb04-0x02ffffff` on the stock image, first boot
  of the pristine NAND, `det_heap_late.txt` (the eight synth sounds and eight drum kits with notes, a tape recording
  played back, a lift, drops into the synth and drum samplers and onto the tape): **0 writer PCs, 0 stores**.
  [I: the sampler's own recording, the album, the radio, disk mode were not run; op1emu has no read watch, so reads
  were not traced: the stock reading memory it never writes is not a risk to the arena.]
- **Static** [C te-op1-cfw `docs/memory-map.md` §6]: regions A and B are not loaded by the LDR, not in the heap
  table, and no address constant of the stock points into them. te-boot uses region A but does not run in app mode,
  and the boot picture is the app's, at `0x02000000` (`tools/boot_logo.py`), so the arena is not zero at boot: every
  block is zeroed when taken.
- **coop** [C]: the only fixed addresses in the two regions are the core's link address and `near` window
  (`coop_cb.ld`), `inject_app.py`'s bounds (`REGION_START` / `REGION_END`: the image, not the arena) and the clipboard
  pool. The old delay line at `0x02d00000` went with p6k. The core's `.bss` is an LDR FILL block inside the image;
  nothing else is filled.
- **CPLB** [C / I]: both ranges lie inside the two 4 MiB pages `0x02800000` and `0x02C00000`, each with a data and
  an instruction entry in the stock tables (memory-map §4: `0x02C00000` DCPLB `0x0003101d` write-back cached, ICPLB
  `0x00031005`, both visible; `0x02800000` ICPLB flags visible, DCPLB flags encrypted [I]).
- **On a device** [C for the pages, I for the new addresses]: the core has run from region A's first 0.75 MiB since
  milestone 1; region B was written and executed by coop itself (p6c put code at `0x02810000` and ran it; the first
  lift overwrote it: the p6d note), and the stereo clipboard writes it on every lift. hundekraft's kennel, which ran
  on the owner's unit, keeps its fixed code arena at `0x02980000..0x02C00000` (the same range as arena B) and its
  buffer pool and file staging at `0x02C00000..0x03000000` (`kn_mem.h`) [I: which of those ranges the kennel
  versions the unit ran really used]. Region A above `0x02CC0000` has not been written by coop on a device.
- **Code in both ranges.** Images go wherever the next block fits, range A first; a set under 3.1 MiB never puts
  anything in region B. `code_sync` (flush, ssync, iflush, csync over the relocated range) runs after every
  relocation as since e4b; op1emu models no caches, so this stays [I] until the device test.
- **PCREL24 reach** [C in the loader]: a plugin's calls into the core are direct when the target is within 16 MiB,
  which every core export now is from both ranges (heap 0 was not: every call went through a stub); a target out of
  reach still gets a stub (`kn_relocate_far`; room for one per import is in every image block), so no call can be
  out of reach. Calls from the core into a plugin are through pointers.
- **Not measurable in op1emu, for the device test** [I]: kennel measured a cold cache-line fill at 354 cycles in the
  SDRAM bank of `0x02xxxxxx` against 193 in heap 0's (its rackverb README, "K1b"), and moved its arena into heap 0
  for that. e12 moves plugin code and state the other way. The core has always run from that bank; what it costs
  the plugins is the device's to say (the `cost` and `engines` lines against the e11 stats file).

### Position buffers: four, one in the budget

Chosen: (c), both parts, in their simplest safe form.

- **The synth and drum positions share one buffer** (slots 0 and 1). The audit called this inferred from the stock's
  behaviour; it is provable in coop's own code [C]: `coop_fx_render_mono` renders at `g_fx_pos`, the position of the
  stock's last effect construction, not at a position the stock passes per block, and `g_fx_pos` only changes in
  `coop_fx_init_mono`, which now forgets what **both** positions had initialised (`g_cur[0] = g_cur[1] = -1`). So the
  plugin's `init` (e8: the restart, nothing preserved) always runs before the first block after a synth / drum
  change, and an effect screen sees the other position as not live. Gate: `fxctl p0` / `p1` init counts across
  synth / drum changes.
- **Each buffer is E bytes** (the largest 32-rounded `"scratch"` among the loaded scratch files), zeroed, carved from
  the arena at the end of the boot scan. **The budget charges one** (so a loaded scratch effect can always run
  somewhere); up to three more come from what the arena has left. With all four (every set that leaves 3 x E free:
  404,352 bytes with the present large effects) each position has its own from boot, as before e12, and nothing
  can fail.
- **With fewer than four**, a position gets a buffer on its first use and keeps it for the session
  (`fxbuf_claim`: a constant-time take from the carved ones with interrupts masked for two words; it allocates
  nothing, so it is safe in the audio interrupt, where positions 0-2 select). A scratch effect selected at a
  position that gets none **does not run there**: FX 1 passes the instrument / master through dry, FX 2 stays off;
  its screen shows its idle state (`view->live` 0). Named in the stats (`plugfx <name> no memory for this position:
  slots ...`, `fxbuf_refused N`) and the inventory (the file's reason, though it is `loaded`). It runs at the
  positions that have a buffer; effects without `"scratch"` and stock effects are not affected.
- Why not buffers sized to the effect selected at each position: with a bump arena that needs a free list and
  growth, and the worst case (each position cycling through the sizes) takes more than four of the largest; whole
  buffers are bounded (4 x E = 539,136 bytes today), constant-time, and in every set that is not within 0.4 MiB of
  full identical to e8's behaviour. Why not charge all four: then nothing could fail, but 404 KB of the bar would be
  held back for positions most sets never use at once.
- `coop_fx_scratch(slot, &bytes)` is unchanged for a plugin: the slot's buffer, fixed once the slot has one, 0 before.
  Slots 0 and 1 return the same address.

### The e12 cost rule (to port: `web/src/core/plugins/memory.ts` implements e7-e11's)

```
r32(n)  = (n + 31) & ~31                       every arena block (no heap header; e7-e11: blk(n) = (n + 15) & ~7)
cap     = bss_offset + bss_size + 3 + 12 * imports             (no "+ 32": the arena block is already aligned)
image   = r32(cap)
effect, old model (no scratch flag):   5 * image
effect, scratch:                       image
synth engine:                          image + 6 * r32(voice_bytes)        (voice_bytes <= 8192; nothing when 0)
+ screen object, as e9-e11 decide it:  r32(240) = 256           (sizeof(struct escr) = 240)
+ control table, NEW:                  r32(1384) = 1408         when the header's extension table has tag 6
                                                                (controls) with a non-empty text (sizeof(struct ctls))
need(file) = the sum of its lines above
E          = the largest r32(scratch) among the set's scratch effects (0 without one)
used(set)  = sum of need(file) + E             <- ONE position buffer, not blk(5 * E + 32)
budget     = 5,898,240 bytes on e12           (the bar's 100 %)
fits       = used(set) <= budget
```
No longer charged: four of the five position buffers, the 8-byte heap headers and the 32-byte alignment slack per
block, the staging block's side effects. Newly charged: the control table (1,408 bytes for a file with controls).
Worth a second mark on the bar: `sum of need + 4 * E <= budget` means every position can run a scratch effect
(always true below 5,359,104 bytes of `need` with today's E = 134,784); between that and the budget the files all
load but only 1-3 positions get a buffer. The device reports the same figures: the `plugmem` line (`budget`, `used`)
and the inventory (`budget`, `used`, per file `need` and `scratch`: `docs/sysex.md`).

The total does not depend on the order; which file is refused does. **e12 loads the files in name order** (bytewise
ascending by file name), not directory order: yaffs lists a directory in another order after a NAND's first boot
[C op1emu, the arena gate: the same 27 files, `freq_shift` and `fickle` refused on the first boot, a filler on the
second], so with directory order the refused file changed from boot to boot. Now it is the same every boot and a
host can name it: walk the files by name and refuse each one that would take `used` over the budget. (Which 32
files are taken when there are more is still the directory's order; plugin numbers come from the name map and do
not depend on any order.) One case the rule cannot
see [C in the code]: the arena is two ranges and a block is never split, so when the next block fits neither range's
remainder the file is refused with `plugin memory full` although the budget had room. The unusable remainder is
smaller than that block; with the catalogue's sizes (rings 667,680, the rest under 30 KB, buffers 134,784) it only
matters within about one such block of the limit.

The 13 catalogue files on e12 [C op1emu]: `plugmem budget 5898240 used 980992` (need 846,208 + one buffer 134,784;
16.6 % of the bar), `fxbufs 4`, `arena 1385344` (the need and all four buffers), all in range A, `clip 4194304`.
On e11 the same set was 1,502,128 of 1,769,472 (84.9 %).

### The clipboard (`core/sdram/tape_edit.cc`)

- The pool starts at `0x02800000` as before; its size is `coop_clip_pool_bytes()`: the floor until the scan has
  ended, then all of region B below the arena's lowest block. The four slots (one per track, the stock's) share it.
- **A lift that does not fit** keeps its left channel in the stock's slot and takes no right channel: the clip drops
  as mono (right = left), counted in `mono_fallbacks`. Nothing else changes: no error, the tape is edited as always.
  This is the behaviour e11 had past 47.5 s; on e12 it starts at 17.8 s only when the plugins fill the arena.
- **Fixed on the way** [C in the code]: until e11 a lift's right-channel samples were never given back until the
  tape was erased, so after 47.5 s of lifts in one session every later lift was mono. e12 releases a track's old clip
  when that track is lifted again (the samples above it move down, the other slots' pointers follow; main loop,
  beside the lift's file I/O). The pool therefore holds the four current clips, which is what the floor is sized for.
  The move is proven on the host with the firmware's own function (`tests/host/clip_pool_test.cc`: tape_edit.cc
  included whole, the pool mapped at its address, 1,800 random lifts on three pool sizes, every slot's samples
  checked after each) and reached in op1emu by `tests/sim/det_tape_relift.txt` [C host, C op1emu].
- Stats: the `edits` line gains `pool` (samples), `pool_used`, `pool_moves`.
- Test switch `--set-word g_coop_clip_max=BYTES`: a smaller pool, to gate the mono fallback with a short clip.

### Stats and inventory

```
plugmem budget 5898240 used U over_budget N heap_short 0 skipped N badname N tape_node 524288 heap_free_boot F
        scratch_files S fxbuf E fxbuf_mem M fxbuf_short K fxbufs N fxbuf_refused R arena A arena_a Aa arena_b Ab clip C
plugfile <file> <failed|disabled|skipped> needs <bytes>: <reason>
plugfx <name> no memory for this position: slots <slot numbers>
```
The line keeps its shape (the site parses `plugmem budget B used U over_budget N heap_short N ...` and the
`plugfile` lines). `heap_short` is always 0. `needs` = the file's `need` (its own blocks, without the buffer).
`fxbuf_mem` = fxbufs x fxbuf. `arena` = bytes really taken (need, every buffer, blocks of files refused after the
last buffer check); `arena_a` / `arena_b` by range; `clip` = the clipboard pool in bytes. The inventory's refusal
text is unchanged in shape: `over the plugin memory budget (needs N KB, L KB of 5760 KB left)`, N = need + what the
file would grow the one buffer by. Inventory fields: `docs/sysex.md` "INVENTORY on e12".

Test switches (image time): `g_coop_plug_budget` (a smaller budget), `g_coop_fxbuf_max` (carve at most N buffers),
`g_coop_clip_max`. Build tag `e12`.

**Gate** (op1emu; the table and the figures are in `docs/device-tests.md` "e12") [C op1emu]: no-plugin regression
against e11; the 13 files on a first and second boot with heap 0 as a boot without plugins leaves it; the arena
filled to 99.4 % with 13 test engines and a file over the budget named; scratch effects at every position, two at
once, switched repeatedly, with one buffer for five positions; the clipboard whole, at a 64 KiB test size (mono
fallback) and at its floor; who writes the two regions; saw and rings with their voice state in the arena; the
inventory over USB/IP.

## e13 (2026-11-21): where plugin memory goes is a boot policy; images and voice state back in heap 0 by default

e12 on the owner's OP-1 (2026-11-21, read over USB MIDI with `tools/coop_usb.py stats`; the four stats files are in
`docs/device-stats/e11_2026-11-21_*` and `e12_2026-11-21_*`): **the memory side is confirmed and the CPU side is not
acceptable.** e13 keeps what was free and makes the rest a choice that can be measured on the device with a file
write and a power cycle, no flash. Built and gated in op1emu; the device test is pending (`docs/device-tests.md`
"e13").

### What the device said about e12 [C device]

- Memory, as built: 13 loaded, `plugmem budget 5898240 used 989248 ... heap_free_boot 16044276 ... fxbufs 4 ... arena
  1393600 arena_a 1393600 arena_b 0 clip 4194304`; the inventory's new fields read.
- **rings 0.10, six voices** (the same file on both cores): whole audio callback per 5 s window 367-403 k cycles a
  block on e11 (window maxima 450-660 k), **457-520 k on e12 (maxima 600-856 k: dropouts, "very laggy")**; the main
  loop's `io_gap_max` up to 25 M cycles on e11, 204 M on e12. Nothing sounding: 91-92 k on both.
- **fickle 0.2 at synth FX 1 on a sampler** (the same playing on both): playing windows 255-257 k a block on e11,
  262 k on e12; blocks over the stats mark ~300 against 971.
- The cost lines with the performance monitor's stall counters (mode 0: p0 = code fetch stall cycles, p1 = data
  stall cycles, averages per call):

  | per call | e11 (plugins in heap 0) cycles / code stall / data stall | e12 (plugins in the arena) |
  |---|---|---|
  | `fx1_plugin` (fickle, the same scenario) | 29,615 / 11,427 / 4,308 | **43,188 / 22,398 / 7,742** |
  | `eng_rings` per voice render (`plugin_own`; different sessions) | 24,892 / 6,060 / 4,423 | 27,529 / **10,420** / 5,553 |
  | `sampler` voices per block (`synth`, stock code, the fickle runs) | 49,950 / 2,253 / 4,130 | 45,172 / 2,405 / 4,123 |
  | `stage` (core code in region A, both cores) | 12,664 / 5,498 / 1,243 | 12,993 / 6,092 / 1,145 |

  **The plugins' own code stall cycles about doubled** (fickle x 1.96, rings x 1.72) and their data stalls rose by a
  quarter (rings, whose state is `.bss` in its image) to 80 % (fickle, whose state is the position buffer); the
  instructions executed did not change (cycles less stalls: 13.9 k and 13.0 k for fickle). Code the placement did not
  move (the core's stage, the stock sampler) costs what it did. So the whole regression is stall time of plugin
  code and data that moved from heap 0 to region A.
- The session figures of the two rings runs are not like for like (the e12 session also ran effects at FX 1 and
  instrument FX 2, `s2_instr=61395` avg a block in some windows); the windows above are the ones the coordinator
  matched. e13 adds per-window sums so the next comparison needs no matching (below).

### Why the arena is slower: what the CPLB tables say, and what they do not [C for the decode, I for the cause]

The stats dump the 16 data and 16 instruction CPLB entries (address / data word). Decoded with the BF52x fields
(DCPLB_DATA: bit 0 VALID, 1 LOCK, 2 USER_RD, 3 USER_WR, 4 SUPV_WR, 7 DIRTY, 12 L1_CHBL = cacheable, 14 WT =
write-through, 15 L1_AOW, 17:16 page size, 3 = 4 MB; ICPLB_DATA: bit 0 VALID, 1 LOCK, 2 USER_RD, 9 LRUPRIO, 12
L1_CHBL, 17:16 size):

| Page(s) | DCPLB word | Meaning |
|---|---|---|
| `0x00000000..0x00C00000` (heap 0, four pages) | `0003109f` | 4 MB, valid, **locked**, user read / write, supervisor write, dirty, **cacheable, write-back** |
| `0x01000000..0x01C00000`, `0x02400000`, **`0x02C00000`** (region A), `0x03400000..0x03C00000` | `0003109d` | the same without LOCK: **cacheable, write-back**, dirty |
| `0x02000000`, `0x03000000` (the display buffers) | `0003501d` | cacheable, **write-through**, not locked |
| `0xFF800000` (L1 data) | `0003401f` | locked, not cacheable (it is L1) |
| **`0x02800000`** (region B) | no entry in either dump | 17 pages want 16 entries: the page nobody is using is out. Neither session touched region B (`arena_b 0`, `lifts 0`) |

Every SDRAM instruction entry is `00031005` (4 MB, valid, user read, **cacheable**, no lock, no LRU priority), region
A's and region B's included; `DMEM_CONTROL 0000101b` = data cache on, CPLBs on, bank A only (16 KB of data cache),
`IMEM_CONTROL 00000007` = instruction cache and CPLBs on, no way locked. The two cores' tables are the same but for
which instruction pages are out (e11 has `0x00000000`, where its plugins' code was, and lacks `0x00400000`; e12 the
other way round).

**So the cache policy is not the cause, and there is no CPLB fix** [C]: region A is cached exactly as heap 0 is
(cacheable, write-back, 4 MB pages). The only difference is LOCK, which decides whether the stock's miss handler may
swap the entry out; region A's entry is present in every dump, and e12 needed fewer instruction pages than e11, not
more. A per-block CPLB swap is not excluded by two snapshots, so e13 counts it: every stats window the 32 address
words are compared with the last window's (`cplb ... dcplb_changes N icplb_changes N`). No CPLB entry is written by
e13: nothing in the data says it would help, and a wrong entry faults at boot.

What is left [I]: either a cache line costs more to fetch from the `0x02xxxxxx` part of the SDRAM than from heap 0
(kennel measured 354 against 193 cycles for a cold line on its units and moved its code arena into heap 0 for it:
rackverb README, "K1b"; the factor matches the x 1.7-2.0 of the code stalls here), or the plugins miss the cache
more often there. Against the first: coop's own boot probe (4 KB of NOPs in the core's text, region A) costs
26,446 / 27,516 cycles cold on this unit (e11 / e12 stats, `icache_l0`), **199-208 stall cycles a line: kennel's
heap-0 figure, measured in region A**. But that probe runs at boot, before the GUI, its display traffic at
`0x02000000` and the audio exist, and it runs nothing but code from one place; the plugins fetch code and data from
the same SDRAM bank as the core's own code and data and the display buffer the stock clears every frame, and an
SDRAM keeps one row open per internal bank [I: the controller's registers are not known here]. e13 measures instead of
guessing, on the device, when the policy file asks (`probe=1`):
- **the live fill probe**: at every stats window, from the main loop while the OP-1 plays, the same 4 KB of NOPs cold
  in region A and cold from a copy in heap 0, and 8 KB of data cold in region A and in heap 0 (`fill ... code_a_min /
  _avg code_heap_min / _avg data_a_... data_heap_... code_warm data_warm`, cycles a pass; a cold line = (cold -
  warm) / 128 for code, / 256 for data);
- **the SDRAM controller and PLL registers**, read once at boot (`sdram sdgctl= sdbctl= sdrrc= sdstat= pll_ctl=
  pll_div=`): CAS latency, tRP, tRCD and the clock ratio say what a row change costs;
- **`pf=1`** counts cache line fills instead of stall cycles (the cost lines' p0 / p1), so stall cycles per fill and
  fills per render can be had for the same playing under two policies.

### The placement policy

Four classes, each to heap 0 (as e11) or the arena (as e12): **`eng`** a synth engine's image (code, data, `.bss`),
**`fx`** an effect's image, **`voice`** the engines' per-voice state, **`buf`** the effect position buffers. Screen
objects, control tables and the boot scan's staging block are cold and always the arena's. The per-kind split of the
images falls out of the loader (an engine and an effect are loaded by two functions); a split of one image into text
and `.bss` does not: an image is one relocated block and its relocations assume one base (`plugin_load.cc`), so
rings' ~113 KB of code cannot go to heap 0 while its ~550 KB of tables and delay lines stay in the arena without a
change to the file format's loader. Not done.

**The built-in default: `eng=heap fx=heap voice=heap buf=arena`.** Why: what the device measured as expensive is
plugin code (stalls doubled) and the state inside the images (rings); that goes back where e11 had it, and e11's
figures for rings are the owner's accepted ones. The position buffers stay in the arena because that is where e12's
capacity win is cheap: fickle's data stalls rose 3.4 k cycles a block with its 135 KB state there (0.6 % of a block;
[I] one session each), and they free 539 KB of the heap budget, which is now all for code and voice state. If the
device says the buffers cost more than that, `buf=heap` is one token (the 13 files fit either way).

**The policy file: `/yaffs2/user/coop_place.txt`** (SysEx PUT writes it: `coop_usb.py --write put FILE --to
/yaffs2/user/coop_place.txt`; applied at the next boot). ASCII tokens separated by spaces or newlines, later ones win:

| Token | Meaning |
|---|---|
| `eng=heap` / `eng=arena`, `fx=`, `voice=`, `buf=` | that class |
| `img=heap` / `img=arena` | `eng` and `fx` |
| `all=heap` / `all=arena` | all four (`all=heap` is e11's placement with four buffers, `all=arena` is e12) |
| `pf=0`..`pf=4` | the performance monitor's mode (`docs/performance.md`; 0 stall cycles, 1 line fills) |
| `probe=1` / `probe=0` | the live fill probe and the `sdram` line (12.3 KB of heap 0, ~3 M cycles every 5 s) |

No file: the default. An empty file: a valid file that changes nothing. **An unknown token, a bad value, or 128 bytes
or more: the whole file is ignored** (the default; `place_src 2`), never read in part. The file is read into a fixed
buffer and compared byte by byte: no content can fault.

**The boot marker.** A boot that reads a valid policy file writes `/yaffs2/user/coop_place.try` before anything is
placed and deletes it once the main loop has run for a second after the plugin scan (the tape's cache is built by
then: a heap policy that starved it, the e6 hang, would have halted first). A boot that finds the marker ignores the
policy file and runs the default (`place_src 3`), every boot, until a host deletes the marker (`coop_usb.py --write
delete /yaffs2/user/coop_place.try`) or the policy file. So a policy that hangs the boot costs one more power cycle:
the OP-1 then boots on the default with SysEx up. (Switching off in the first seconds of a boot with a policy file
leaves the marker too; the stats say so, delete it.) Without a policy file nothing is written. The worst case, a
core that does not boot at all, is as always: hold COM at power-on, flash e11 or stock; te-boot is untouched.

### Two budgets

| | Heap budget | Arena budget |
|---|---|---|
| Size | **1,769,472 bytes (1,728 KiB)**, e11's | **5,898,240 bytes (5,760 KiB)**, e12's |
| Counts | whatever the policy puts in heap 0 | whatever it puts in the arena, and always the screen objects and control tables |
| Guard | `heap_room_ok` before every take, as e7-e11: the tape's 24 nodes, one spare and 512 KiB must still fit (`not enough memory left for the tape`) | the arena's own bounds |

Why the heap budget is e11's number unchanged: it was set by what heap 0 can give, not by what kind of bytes take it
(`docs/plugins.md` "e11": 2,729,484 bytes free after a first boot without plugins, 742,024 of late allocations by
coop itself, each of which may fail harmlessly, 201,012 left at a full budget in op1emu). The buffers leaving it
does not change that sum; it means the whole 1,728 KiB is now for images and voice state (on e11 the 13 files used
1,510,352 of it, 673,960 of that the buffers; on e13's default 833,168). The control tables (e11: ~22 KB of heap 0
the budget did not count) are in the arena since e12, which is margin gained, not spent.

A file loads when its heap part fits the heap budget (and the guard) **and** its arena part fits the arena budget;
otherwise it is refused before anything is taken, `over the plugin memory budget (needs N KB, L KB of B KB left)`
with the figures of the budget that refused it. Files load in name order (e12).

**The 13 catalogue files** (rings 0.10, the 2026-11-21 catalogue) [C op1emu, and the rule's own sum]:

| Policy | heap_used of 1,769,472 | arena_used of 5,898,240 | `budget` / `used` reported |
|---|---|---|---|
| default `eng=heap fx=heap voice=heap buf=arena` | **833,168** (47 %) | 156,416 | 1769472 / 833168 |
| `all=heap` (e11's placement, four buffers) | 1,372,344 (78 %) | 21,632 | 1769472 / 1372344 |
| `all=arena` (e12) | 0 | 989,248 | 5898240 / 989248 |
| `eng=heap fx=arena voice=heap buf=arena` | 669,192 | 320,096 | 1769472 / 669192 |
| `eng=arena fx=heap voice=heap buf=arena` | 163,976 | 825,568 | 1769472 / 163976 |

(rings is 666,872 bytes of the heap figure: its image, of which ~550 KB is `.bss`. rings and saw declare no
per-voice state, so `voice=` moves nothing in this set.)

### The rule for the site (what to compute for e13)

```
blk(n) = (n + 15) & ~7        r32(n) = (n + 31) & ~31        cap = bss_offset + bss_size + 3 + 12 * imports
copies = 5 for an effect without the scratch flag, else 1      E = the largest r32(scratch) in the set (0: none)
place  = the header's `place` field: eng, fx, voice, buf each heap | arena   (default eng=heap,fx=heap,voice=heap,buf=arena)

heap_need(file)  = (its image is in heap ? copies * blk(cap + 32) : 0)            image: eng for a synth, fx for an effect
                 + (synth, voice=heap, voice_bytes > 0 ? blk(6 * r32(voice_bytes) + 32) : 0)
arena_need(file) = (its image is in the arena ? copies * r32(cap) : 0)
                 + (synth, voice=arena ? 6 * r32(voice_bytes) : 0)
                 + (screen ? 256 : 0) + (controls ? 1408 : 0)                     as e12
heap_used  = sum heap_need  + (buf=heap  and E ? blk(4 * E + 32) : 0)            all four buffers
arena_used = sum arena_need + (buf=arena ? E : 0)                                 one buffer; up to three more are carved
fits       = heap_used <= heap_budget (1,769,472)  and  arena_used <= arena_budget (5,898,240)
```
Walk the files by name and leave out each one that would break either inequality (as e12's walk with one). With
`buf=arena` the "all four positions" mark is `arena_used + 3 * E <= arena_budget` as on e12; with `buf=heap` all four
always exist. The device may refuse earlier than the heap budget with `not enough memory left for the tape` (the
guard); in op1emu it does not inside the budget.

**What the device reports** (`docs/sysex.md` "INVENTORY on e13"): the e12 fields keep their meaning for a host that
knows one budget: header `budget` / `used` are **the budget that binds** (the one with less room left; the arena's
when the policy puts nothing in heap 0), a row's `need` is the file's own bytes in both pools together, `scratch` as
e12. Added: header `heap_budget`, `heap_used`, `arena_budget`, `arena_used`, `place`, `place_src`; row column 12
`heap` (the part of `need` in heap 0; the arena part is `need - heap`). A host that only knows e12's rule (sum of
`need` + E against `budget`) overestimates on e13's default by the arena parts and E (about 156 KB for the 13
files): it warns early, never late.

### Stats

```
plugmem budget B used U over_budget N heap_short N ... clip C heap_budget HB heap_used HU arena_budget AB arena_used AU
        place_eng 1 place_fx 1 place_voice 1 place_buf 0 place_src S          (1 heap 0, 0 the arena; S: 0 default, 1 file,
                                                                               2 malformed, 3 the marker was found)
place eng=heap,fx=heap,voice=heap,buf=arena src=default marker_writes N marker_clears N marker_errors N
sdram sdgctl=... sdbctl=... sdrrc=... sdstat=... pll_ctl=... pll_div=...     (probe=1, the device only)
fill n N state 1 code_a_min C code_a_avg C code_heap_min C code_heap_avg C data_a_min C data_a_avg C
     data_heap_min C data_heap_avg C code_warm W data_warm W                 (probe=1)
cplb dmem X imem X dcplb_changes N icplb_changes N
sysex polls N rx N drop N replies N errors N
win / top ... recording R eng C peng C fx C s2 C
```
- **`win` / `top` lines gain four per-window sums** (cycles in that 5 s window): `eng` every synth and drum voice
  render, `peng` the plugin engines' own renders (rings), `fx` a plugin at FX 1, `s2` both FX 2 slots (stock types
  included). With `blocks` and `cb_sum` of the same line a window's rings or effect cost a block is read directly.
- `sysex`: the channel's counters; `drop` is a message that arrived with the queue full.
- `heap_short` counts again. The two `pfsweep_*` lines are printed only when the sweep ran (they were zeros).
- The text stays 16 KiB: when the windows left to print would not all fit, the oldest are left out, so it never
  ends in half a line. `tools/emu_gate.py` `parse_stats` and `tools/coop_usb.py` read the new fields as they are.

Test switches (image time): `g_coop_heap_budget`, `g_coop_plug_budget` (the arena's), `g_coop_place_word` (another
built-in policy), and e12's. Build tag `e13`.

**Gate** (op1emu; the table is in `docs/device-tests.md` "e13") [C op1emu]. op1emu has no caches and no SDRAM
timing: **it cannot show the speed difference between the policies**; that is the device test.

## abyss and prism (2026-11-30): two FFT effects on a shared spectral kernel

- **The kernel** is `plugins/shared/spectral` (README: API, formats, precision, cycles). It is an in-place int16
  real FFT and inverse, N 256-4096, with block floating point.
  - Bins are in bit-reversed slot order, so there is no reordering pass.
  - A resumable job slices one transform over any number of blocks, giving the same bits for every slicing.
  - Simulator cycles: 9.9 k for N 512, 32.4 k for N 2048, 62.7 k for N 4096.
  - The round trip keeps 55-62 dB on noise. That is under the 70 dB first aimed for, which would need 32-bit stages
    at 2x the cost.
  - Plugins list `../shared/spectral/{spectral.c, spectral_tables.c, spectral_bfin.S}`.
- `plugins/Makefile` hands pack.py `../plugins/<id>`, so `make -C plugins` builds the plugins with `../shared`
  sources again.
- **abyss 0.2** is a spectral reverb in the style of Geraint Luff's Atlantis (from its description only).
  - A per-bin tail decays at the knob's RT60 and is resynthesised with random phase for L and R.
  - Grains are 50-100 ms, with shimmer by an interval, drift and freeze.
  - Screen A, Waterfall: lines only, with horizon hidden-line removal.
  - Scratch 54,816 bytes.
- **prism 0.2** is a band-split spectral delay.
  - It has 24 bands with their own times (shape × pattern around the base, or tempo divisions with sync) and feedback
    (damp takes more off the highs).
  - The int8 spectral store holds 2.2 s.
  - Screen C, Sonar.
  - Scratch 110,272 bytes.
- **Cost and gates:** the cycles and the op1emu gates (`tests/sim/det_fx_abyss*.txt`, `det_fx_prism*.txt`) are in
  `docs/device-tests.md` "abyss 0.2 ... prism 0.2". The device test is pending.
- **Opus:** both are also built for Opus 2 as single `.opmod` files (op1-plugins 2.3.0, `tools/sync_coop.py --only`).
- **Fixed values:**
  - abyss: low cut 100 Hz, width full, level 0 dB. The release in the first control plan was dropped, because there
    is no envelope for it to act on.
  - prism: 24 bands, width full, level 0 dB.
- **Open:** hidden palette groups. A screen whose SVG has a `display="none"` palette group must hide it with
  `coop_scr_visible`, or the stock draws it: a stray pixel at the top left. abyss 0.1 showed it, and so does cs_hall's
  screen in the gate screenshots. cs_hall is not fixed yet.
