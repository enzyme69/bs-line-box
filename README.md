# BS Line Box

**Random lines become melody, synth sound, bubbles and words.**

BS Line Box is a playful generative synth firmware for the M-VAVE FM-1,
inspired by Gakken electronic boxes. Press a key and it draws a random
pattern of coloured lines on PCB-green graph paper — and the drawing
*is* the music: the amber line is the melody, the cyan line is the
waveform, bubbles riding the lines twinkle, and typed letters spell
savable, playable words.

Concept and design by **Blender Sushi**, built with
Muse. Free software under **GPL-3.0-only** (see [LICENSE](LICENSE) and
[CREDITS.md](CREDITS.md)).

![Bubbles on the lines](assets/bs-line-box-bubbles.png)
![Word mode](assets/bs-line-box-word.png)
![Alphabet wave sound](assets/bs-line-box-alphabet.png)
![4x4 grid](assets/bs-line-box-grid.png)

## Status — please read first

- **RemoteFM1 (`.rfm1`) is the recommended way to play.** It runs in the
  RemoteFM1 browser/app/AUv3 host, so there is nothing to flash and
  nothing to brick.
- The firmware is **harness-validated** (automated tests of the audio,
  MIDI, saving and migration behaviour) and is being tested by the
  author via RemoteFM1. It has **not yet been tested on a physical
  FM-1**, so the flashable `.fwsc` build is **experimental**.
- Newer FM-1 units use a different flash chip (UC25HQ80, id
  `0xB36014`; older units use Puya `0x856014`). The Dinghy base this is
  built on supports both, but because BS Line Box itself has not been
  flashed to real hardware yet, treat `.fwsc` as try-at-your-own-risk.
- **Rescue:** if a flashed FM-1 misbehaves, hold **OCT− while switching
  on** to enter rescue/updater mode and reinstall the official M-VAVE
  firmware or another hub firmware from there.
- No warranty. Not affiliated with, or endorsed by, M-VAVE, Gakken,
  RemoteFM1 or Koala Sampler. "FM-1" and "M-VAVE" belong to their
  owners.

## Quick start — RemoteFM1 (recommended)

1. Download `bs-line-box-0.4.rfm1` from the GitHub release.
2. Open RemoteFM1 (browser, standalone app, or the AUv3 in a host such
   as Koala Sampler) and import/load the `.rfm1` file. If BS Line Box
   is listed in the RemoteFM1 catalog, you can also install it from
   there.
3. Press **PLAY** to hear the melody line, mash letter keys to draw new
   lines and pop bubbles, and try **ENV hold** for WORD mode: type a
   word, press PLAY, and it loops as a phrase.

### In Koala Sampler

Load RemoteFM1 as an AUv3, choose BS Line Box, set output to **SPLIT**
(GLO button, or CC30): drums come out hard-left and the clean melody
synth (plus twinkles and word notes) hard-right, so you can sample
them separately from one stereo recording. Melody, harmony, twinkle
and word notes are also sent as MIDI on channel 1, bass on channel 2
and drums on channel 10, and the firmware follows host MIDI clock and
transport.

## Quick start — flashing the FM-1 (experimental)

1. Charge the FM-1 fully and back up anything on it you care about.
2. Connect it with a USB **data** cable, open Chrome or Edge, and use
   the FM-1 Firmware Hub (or another Dinghy-family web installer) to
   install the local package `bs-line-box-0.4.fwsc`.
3. Wait about a minute. If anything goes wrong, use the rescue above
   (hold OCT− at power-on).

Again: this build has not been tested on physical hardware yet. The
`.rfm1` version is the safe, recommended first taste.

## What it does

- **The line is the melody.** Node height = pitch in the selected
  scale (F pentatonic default; major/minor/hijaz too), horizontal
  position = step in the bar, slope = glide, branches = harmony notes,
  intersections = accents. A playhead travels the line as it plays.
- **The line is the waveform.** A second line's heights form the drawn
  wavetable; zigzags, angles and loops shape brightness, filter, echo
  and detune. A live oscilloscope strip shows the actual output.
- **Bubbles twinkle.** Colour-coded bubbles ride both lines. Height is
  pitch, size is velocity/decay, colour is wave family (cyan sine
  bells, green tri, amber saw sparkle, magenta square chip-tinkles,
  gold shimmer). Key presses pop them in SEQ, RANDOM, ALL or NEAREST
  mode.
- **Alphabet wave sounds.** Every letter key has a waveform family —
  vowels are sine, others tri/saw/square — and the letter's strokes
  shape the sound. Save favourite letter sounds (e.g. `K-SAW`) to an
  8-slot library and reuse them as the synth voice.
- **WORD mode.** Type letters to spell a word (up to 12), play it back
  as a looping phrase with twinkles, and save words by name. Presets
  include HELLO, MUSIC, TOKYO, JIMMY, BLENDER, BUBBLE, LINEBOX and
  SUSHI.
- **4×4 grid.** Four lanes (accent, harmony, bass, drums) × four beats,
  each cell a density level, playing locked to the melody line. Grid
  patterns are savable and randomizable.
- **EDIT, RANDOMIZE, GROW.** Edit melody nodes live while it plays;
  re-roll melody, timbre or bubbles separately; or let the ALGORITHM
  grow the line, bubbles and grid bar by bar while the synth drifts —
  then freeze and save the creature.
- **Random switch.** FREE (new pattern every press), LOCK (keep the
  sound, play pitches), MUTATE (small nudges) and KEY (each key owns
  its pattern).
- **Wave shaping.** A morph knob sweeps sine → tri → saw → square →
  drawn-line table, with PWM, wavefold and harmonic tilt.
- **Saving everywhere.** 8 line+grid+bubble slots, 8 letter-sound
  library slots, 8 grid slots and 8 word slots, all persistent.
  Settings migrate forward from earlier BS Line Box versions.

## Controls summary

| Control | Job |
|---|---|
| Letter keys | Play note, draw lines, pop bubbles (behaviour depends on random switch) |
| PLAY | Play/stop the melody line (or the word, in WORD mode) |
| EDIT tap | Cycle knob pages: LINE / WAVE / SYNTH / GROOVE / FUN / BUBBLE |
| EDIT hold | Node edit mode (select, pitch, time, type; add/delete/randomize node) |
| SEL tap | Random switch: FREE / LOCK / MUTATE / KEY |
| SEL hold | 4×4 grid mode |
| ENV tap | Drums on/off (row mute in grid mode) |
| ENV hold | WORD mode |
| LFO tap | WEIRD mutation |
| LFO hold | GROW on/off (freeze by holding again) |
| FX tap / hold | Randomize melody only / timbre only |
| ARP hold | Randomize bubbles only |
| PRESETS encoder | 8 curated lines + grids + bubble constellations |
| ALGORITHM encoder | Full random re-roll |
| SAVE / SEQ tap | Save / recall line+grid+bubble slots (grid or word slots in those modes) |
| SAVE / SEQ hold | Save / recall letter-sound library slots |
| GLO | Output: MIX / SPLIT / DRUMS ONLY / SYNTH ONLY |
| HOME tap / hold | Reset knobs / cycle scale |
| REC | Tap tempo |
| SELECT | Tempo |
| OCT− / OCT+ | Octave (OCT− hold at power-on = rescue, flashed units) |

Knob pages: **LINE** density/wildness/mutate/brightness · **WAVE**
morph/PWM/fold/tilt · **SYNTH** filter/decay/noise/brightness ·
**GROOVE** tempo/harmony/echo/swing · **FUN** grow-rate/probability/
octave-jump/humanize · **BUBBLE** density/twinkle-mix/size/trigger mode.

## MIDI summary

MIDI in on channel 1 (notes act as letter keys, key = note % 27).
MIDI out: melody, harmony, keys, twinkles and word notes on channel 1;
bass on channel 2; drums on channel 10. Program Change 0–7 loads
presets. MIDI clock/start/stop follow the host.

| CC | Job | CC | Job |
|---|---|---|---|
| 20 | Wildness | 41 | PWM |
| 21 | Mutate trigger | 42 | Wavefold |
| 22 | Line density | 43 | Harmonic tilt |
| 23 | Wave morph | 44 | Wave family zones |
| 24 | Filter | 45 | Library recall zones |
| 25 | Decay | 46 | Grid randomize |
| 26 | Noise | 47 | Grid mode |
| 27 | Harmony amount | 48 | Grow-grid on/off |
| 28 | Echo | 49 | Grid clear |
| 29 | Swing | 50 | Save letter sound |
| 30 | Output mode zones | 51 | Bubble density |
| 31 | Play/stop | 52 | Twinkle mix |
| 32 | Random-switch zones | 53 | Bubble size |
| 33 | GROW on/off | 54 | Bubble trigger-mode zones |
| 34 | Randomize zones | 55 | Randomize bubbles |
| 35 | Probability | 56 | Pop bubbles |
| 36 | Scale zones | 57 | Word mode |
| 37 | Grow rate | 58 | Word play |
| 38 | Octave-jump chance | 59 | Word preset zones |
| 39 | Humanize | 60 | Save word |
| 40 | Edit toggle | 61 | Word recall zones |

## Downloads

- `bs-line-box-0.4.rfm1` — RemoteFM1 version (**recommended**)
- `bs-line-box-0.4.fwsc` — flashable FM-1 firmware (**experimental**,
  untested on physical hardware)

Checksums are in the release notes. Source code is in this repository
(`rfm1/` for the RemoteFM1 build, `dinghy/` for the flashable build's
base and app wiring) — GPL-3.0 requires the source to accompany any
copy you share, and it does.

## Credits

- Concept and design: **Blender Sushi**
- Built with **Muse** (Meta)
- Base firmware platform: **Dinghy** by zvenson, standing on
  **Felucca** by Leo Kuroshita (Hügelton Instruments) with SLOOP's
  platform — see [CREDITS.md](CREDITS.md) for the full list
- RemoteFM1 host/catalog by Quixotic7

## Licence

GPL-3.0-only. See [LICENSE](LICENSE). If you share BS Line Box or a
modified version, share the complete corresponding source under the
same licence.
