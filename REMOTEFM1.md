# BS Line Box 0.4 — RemoteFM1 guide

Jimmy's Gakken electronic-box idea, fourth version. 0.2 made the lines
literally the output, 0.3 added alphabet wave sounds, the 4×4 grid and
colour. Jimmy then asked: *"each lines can have bubbles and each bubbles
correspond to sound twinkles, and when key presse, the each bubbles make
unique sound, can be randomized selected, color coded"* and *"did you
take my idea also to make 'word' from letter pressed saveable?"*
**0.4 adds colour-coded twinkle BUBBLES on both lines and WORD MODE:
typed letters spell a savable, playable word. Yes, Jimmy — word is in.**

Load `bs-line-box-0.4.rfm1` in the RemoteFM1 app (standalone or AUv3 in
Koala Sampler). Manifest id `bs_line_box`, version 0.4. **Settings, line slots, sounds,
grids and library migrate from 0.3 (and 0.2/0.1)** — 0.3 settings gain
a bubble constellation and the default word HELLO.


## BUBBLES — every bubble is a unique twinkle

Colour-coded bubbles ride both lines: one on each melody node, one on
each timbre node, plus free-floating bubbles (28 total; density knob
chooses how many are active). **Each bubble is its own sound:**

| Bubble | Sound |
|---|---|
| Height | Pitch (scale-quantized, an octave up; tiny bubbles ping higher) |
| Size | Velocity + decay — big = soft, long bell; small = short, high ping |
| Colour | Wave family: sine cyan pure bell, tri green, saw amber sparkly, square magenta chip-tinkle, **gold = special inharmonic shimmer** |
| Seed | Unique harmonic recipe per bubble — no two twinkles identical |

**Pressing a key pops the bubbles** (flash/expand ring, then they
respawn slightly shifted). Trigger mode on the **BUBBLE knob page**
(EDIT tap cycles LINE/WAVE/SYNTH/GROOVE/FUN/**BUBBLE**: density /
twinkle mix / size / mode):

- **SEQ** — bubbles twinkle in line order (left to right arpeggio)
- **RANDOM** — a random subset in random order, different every press
- **ALL** — every bubble at once, chord shimmer (voice-limited + ducked)
- **NEAREST** — the 6 bubbles nearest the pressed key's position

**ARP hold** (or CC55) randomizes bubbles only, lines untouched.
**PRESETS** each carry their own bubble constellation, **ALGORITHM**
generates a new one with the lines, and **GROW** grows bubbles too:
they drift, new ones appear (density rises), pairs merge (one grows,
one shrinks) or split, families change. Line slots (SAVE/SEQ tap)
store the bubbles with the line. Twinkles are synth-side, so SPLIT
keeps them on the right with the melody; twinkle notes go out MIDI ch1.

## WORD MODE — type a word, save it, play it (ENV hold)

**ENV hold** toggles WORD MODE. Typed letters spell a word on screen
(up to 12 letters, each in its wave-family colour; default HELLO):

- **Type keys** — append letters (heart key = backspace); each letter
  sounds in its family voice and spawns family-colour twinkles
- **PLAY** — plays the word as a looping phrase at tempo: each letter's
  family sound, pitch contour from the alphabet (A low → Z high,
  scale-quantized), twinkles popping per letter; PLAY again stops.
  Word notes go out MIDI ch1, so Koala/DAW can record your word.
- **SAVE tap** — save the word to a slot (named by the word itself,
  e.g. `SAVED WORD JIMMY`); **SEQ tap** recalls saved words
- **SEL tap** — cycle preset words: HELLO, MUSIC, TOKYO, JIMMY,
  BLENDER, BUBBLE, LINEBOX, SUSHI
- **ARP tap** backspace · **FX tap** clear · **ENV hold** back to lines

## Alphabet wave sounds — type a letter, get a complex pattern sound

Every letter key has a **waveform family**, colour-coded everywhere
(header, big letter glyph, timbre line, oscilloscope, library chips):

| Family | Colour | Letters |
|---|---|---|
| **SINE** | cyan | A E I O U (vowels) |
| **TRI** | green | B D G J L P V Y |
| **SAW** | amber/orange | C F K M R T X |
| **SQUARE** | magenta/pink | H N Q S W Z |
| **LINE** (drawn table) | pale gold | heart key |

Typing a letter (panel keys or MIDI notes, key = note % 27):

- sets the wave **morph** to that family's centre (± a per-letter offset,
  so K-SAW and C-SAW are cousins, not twins),
- shapes **PWM, wavefold, harmonic tilt, filter and decay** from the
  letter glyph's strokes (fold/tilt are scaled by family, so sine letters
  stay pure and saw/square letters get the grit),
- rings a little **arp figure** from the glyph rows after the key note,
- and still does the RANDOM SWITCH behaviour (FREE new lines, LOCK lines
  stay but the letter sound changes, MUTATE nudges, KEY recalls).

The header names the sound, e.g. `LINE-4831 K-SAW`, with the big letter
drawn in its family colour on the stage and a **morph bar** (five colour
segments, white marker) plus library/grid slot chips top-right.

### Saved-sound library (SAVE hold / SEQ hold)

- **SAVE hold** — store the current letter sound (family, morph, PWM,
  fold, tilt, filter, decay, noise, timbre line) into the next of
  **8 library slots** in flash. Banner: `SAVED K-SAW-3`.
- **SEQ hold** — recall/use the next saved sound: it becomes the current
  timbre for the melody line, grid harmony/bass and keys. Banner:
  `USE K-SAW-3`.
- CC45 zones recall library slots 1–8 directly; CC50 saves.

## 4×4 GRID patterns (SEL hold)

**SEL hold** toggles GRID MODE. The grid is **4 beats (columns) × 4 lanes
(rows)**, each cell a **density level 0–3** (0 off, 1 on-beat,
2 beat+offbeat, 3 every 16th) — so one bar of 16 steps:

| Row | Colour | Plays |
|---|---|---|
| ACCENT | amber | drum click + melody accent boost |
| HARM | pink | harmony note (MIDI ch1) |
| BASS | blue | bass note (MIDI ch2) |
| DRUM | green | kick on beat, hats offbeat (MIDI ch10) |

- **First 16 keys** (QWER TYUI ASDF GHJK) are the 4×4 pads: press cycles
  a cell 0→1→2→3→0. Knobs: KNOB1 column, KNOB2 row, KNOB3 level,
  KNOB4 mute/unmute row. **ENV** also mutes/unmutes the cursor row.
- **ARP** randomizes the grid, **FX tap** clears it.
- **SAVE tap** (in grid) stores the grid into the next of **8 grid
  slots**; **SEQ tap** (in grid) recalls the next saved grid.
- The grid **plays locked with the melody line** (PLAY), playhead column
  lit. Each of the 8 PRESETS loads its own grid pattern, and line slots
  (SAVE/SEQ tap outside grid) now store the grid with the line.
- **GROW also mutates one grid cell per bar** (toggle: HOME tap in grid
  mode, or CC48). CC46 randomizes, CC49 clears, CC47 grid mode on/off.

## WAVE knob page — adjust the wave further

EDIT tap cycles knob pages **LINE / WAVE / SYNTH / GROOVE / FUN / BUBBLE**:

- **WAVE**: KNOB1 **MORPH** — continuous sine → tri → saw → square →
  drawn-line table (0/25/50/75/100), live on held notes and the melody;
  KNOB2 **PWM** (square pulse width); KNOB3 **FOLD** (wavefold grit);
  KNOB4 **TILT** (harmonic tilt, dark↔bright). The scope trace and morph
  bar update as you turn.
- **LINE** density/wildness/mutate-step/brightness · **SYNTH**
  filter/decay/noise/brightness · **GROOVE** tempo/harmony/echo/swing ·
  **FUN** grow-rate/probability/octave-jump/humanize · **BUBBLE**
  density/twinkle-mix/size/trigger-mode (SEQ/RANDOM/ALL/NEAREST).

## Colours

Sine cyan, tri green, saw amber, square magenta, drawn-line pale gold —
in the header, letter glyph, timbre line, scope and library chips.
Melody line segments are coloured by pitch height (blue low → green →
yellow → orange → pink/violet high); node types keep their colours
(NOTE red, REST grey, TIE blue, ACCENT white, GLIDE green, LOOP pink).
Grid rows are amber/pink/blue/green with white level pips; saved library
chips take their sound's family colour, grid slot chips are amber. All on
the PCB-green graph paper.

## The lines are still the output (0.2 core)

**MELODY LINE** (thick, pitch-coloured): node height = pitch in the
selected scale (F-PENT default, F-MAJ/F-MINP/HIJAZ via HOME hold), x =
step in the bar, slope = glide, pink branch = harmony, intersections =
accent + click. PLAY auto-plays with travelling playhead and sounding
node lit; melody MIDI out ch1.
**TIMBRE LINE** (family colour): node heights = drawn wavetable (morph
100), zigzag = brightness/noise, angles = cutoff/resonance, loops =
echo, spread = detune; live oscilloscope strip at the stage bottom.

- **EDIT hold**: node editing (KNOB1 select, KNOB2 pitch preview, KNOB3
  time, KNOB4 type, ARP add, SEQ delete, FX randomize node, SEL scale);
  editing while playing changes the melody live.
- **FX tap** randomize melody only · **FX hold** timbre only ·
  **ALGORITHM** encoder full re-roll · **LFO hold** GROW on/off (line
  grows, synth drifts, grid mutates; hold again to freeze) · **LFO tap**
  WEIRD mutation.
- **SEL tap** RANDOM SWITCH FREE/LOCK/MUTATE/KEY · **PRESETS** encoder
  8 curated lines+grids (ARP steps back outside grid) · **SAVE/SEQ tap**
  8 line+grid slots · **ENV** drums (row mute in grid) · **HOME tap**
  reset knobs (grow-grid toggle in grid) · **REC** tap tempo ·
  **SELECT** tempo · **OCT** octave.
- **GLO** output MIX / **SPLIT (drums hard-left, synth+melody
  hard-right, no bleed)** / DRUMS ONLY / SYNTH ONLY.

## Koala Sampler / DAW (MIDI channel 1 in)

- **MIDI out**: melody + harmony + keys + grid harmony + **bubble
  twinkles + word notes** ch1, bass + grid bass ch2, drums + grid
  accent/drums ch10.
- CC20 wildness · CC21 mutate · CC22 density · **CC23 wave morph** ·
  CC24 filter · CC25 decay · CC26 noise · CC27 harmony · CC28 echo ·
  CC29 swing · CC30 output zones · CC31 play/stop · CC32 switch zones ·
  CC33 GROW · CC34 randomize zones · CC35 probability · CC36 scale
  zones · CC37 grow rate · CC38 octave-jump · CC39 humanize · CC40 EDIT
  toggle · **CC41 PWM · CC42 fold · CC43 tilt · CC44 wave family zones
  (sine/tri/saw/square/line) · CC45 library recall zones · CC46 grid
  randomize · CC47 grid mode · CC48 grow-grid · CC49 grid clear ·
  CC50 save letter sound**. Program Change 0–7 presets (line + grid).
- MIDI clock / Start / Stop follow the host (SYNC AUTO). Sampling: GLO →
  SPLIT, PLAY, record stereo — drums left, clean melody synth right.
  Type letters to audition sounds, SAVE-hold the keepers, sweep CC23
  morph over a frozen line, pop bubbles with CC56 in RANDOM mode, or
  record a typed word (ENV hold, PLAY) straight into Koala.

Note: the firmware gets one stereo output from the host (no multi-bus
AUv3), so SPLIT is the separation workaround, as in BS Avatars.

## Licence

GPL-3.0-only (Dinghy/Felucca lineage). Source in `dinghy/` and `rfm1/`
must accompany any sharing. Harness-validated only (51 checks in
`rfm1/test-0.4.mjs`: SEQUENCE bubble notes exactly match bubble x order
+ height pitch, RANDOM subset varies, ALL chord span 190 ms, NEAREST
pops 6, big-bubble tail ratio 0.73 vs small 0.31, word JIMMY typed/
saved/recalled/played with notes 62/60/65/65/79, preset/algorithm/grow
bubbles, SPLIT twinkles right-only, regression line=melody + alphabet,
persistence, 0.3/0.2 migration) — untested in the actual iOS RemoteFM1
app and on FM-1 hardware; Jimmy's iPad is the first test.
