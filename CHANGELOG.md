# Changelog

All versions by Blender Sushi, built with Muse.
Settings, slots and libraries migrate forward between versions.

## 0.4 — Bubbles and WORD

- Colour-coded **bubbles** ride both lines (28 total). Each bubble is a
  unique twinkle: height = pitch, size = velocity/decay, colour = wave
  family (cyan sine bell, green tri, amber saw sparkle, magenta square
  chip-tinkle, gold inharmonic shimmer), seed = unique harmonic recipe.
- Key presses **pop** bubbles in SEQ / RANDOM / ALL / NEAREST trigger
  modes (new BUBBLE knob page: density, twinkle mix, size, mode).
  ARP hold randomizes bubbles only; presets carry constellations,
  ALGORITHM generates new ones, GROW drifts/merges/splits them.
- **WORD mode** (ENV hold): type letters to spell a word (12 max, in
  family colours), PLAY loops it as a letter-sound phrase with
  twinkles, SAVE/SEQ save and recall 8 word slots named by the word.
  Preset words: HELLO, MUSIC, TOKYO, JIMMY, BLENDER, BUBBLE, LINEBOX,
  SUSHI. Word notes go out MIDI channel 1.
- MIDI CC51–61 for bubbles and word mode. Twinkles stay on the synth
  side of SPLIT output.

## 0.3 — Alphabet waves, 4×4 grid, colour

- **Alphabet wave sounds:** each letter key has a waveform family
  (SINE cyan vowels, TRI green, SAW amber, SQUARE magenta, LINE gold
  heart key); glyph strokes shape morph, PWM, wavefold, tilt, filter
  and decay, plus an arp figure. Sounds are named like `K-SAW`.
- **Saved-sound library:** SAVE hold stores a letter sound in one of 8
  slots; SEQ hold recalls it as the current voice.
- **4×4 grid** (SEL hold): accent/harmony/bass/drum lanes × 4 beats,
  cell density 0–3, first 16 keys as pads, randomize/clear, 8 savable
  grid slots, plays locked with the melody line; GROW mutates a cell
  per bar.
- **WAVE knob page:** continuous morph sine → tri → saw → square →
  drawn-line, plus PWM, fold and tilt, live with scope and morph bar.
- Colour-coding throughout: family colours, pitch-coloured melody
  segments, coloured grid rows and slot chips, on PCB graph paper.
- MIDI CC41–50.

## 0.2 — The lines are the output

- The amber **melody line** literally plays: node height = pitch in a
  selectable scale (F pentatonic/major/minor/hijaz), x = step, slope =
  glide, branches = harmony, node types note/rest/tie/accent/glide/
  loop, travelling playhead, melody MIDI out.
- The cyan **timbre line** is the waveform, with a live oscilloscope
  strip showing the actual output.
- **EDIT mode** (EDIT hold): select/move/type nodes with audible
  preview, add/delete/randomize nodes, edit while playing.
- **Split randomize:** FX tap re-rolls melody only, FX hold timbre
  only, ALGORITHM full re-roll.
- **ALGORITHM GROW** (LFO hold): each bar grows nodes/branches/
  ornaments and drifts the synth; hold again to freeze and save.
- FUN knob page (grow rate, probability, octave jumps, humanize);
  MIDI CC33–40.

## 0.1 — Random lines become synth patches

- First version of Blender Sushi's Gakken electronic-box idea: keys generate
  random line patterns (seeded from each key's letter skeleton) and the
  pattern deterministically becomes a synth patch — line heights are
  the wavetable, zigzags brightness/noise, angles filter, intersections
  groove steps, loops echo. Each pattern names itself `LINE-####`.
- **Random switch:** FREE / LOCK / MUTATE / KEY.
- Knob pages LINE/SYNTH/GROOVE, pattern groove with drums, 8 presets,
  ALGORITHM surprise, WEIRD mutation, 8 savable pattern slots.
- Koala-friendly SPLIT output (drums left, synth right), MIDI in/out
  and CC control from the start.
