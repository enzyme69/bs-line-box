# BS Line Box 0.4 — flashable firmware install

`bs-line-box-0.4.fwsc` (identity `FM-1_964`) is the standalone version that
lives on the FM-1 itself. The RemoteFM1 version (`bs-line-box-0.4.rfm1`,
see REMOTEFM1.md) is Jimmy's usual route and needs no flashing.
Settings, line slots, sounds and grids migrate from 0.3 (and 0.2/0.1);
0.3 settings gain bubbles + the default word HELLO.

## Install

1. Charge the FM-1 fully (flashing writes on battery) and back up anything
   on it you care about.
2. USB data cable straight into the computer, open Chrome or Edge.
3. Firmware Hub (or any Dinghy-family web installer) → install local
   package → pick `bs-line-box-0.4.fwsc` → wait about a minute.

## Rescue

If anything goes wrong: **hold OCT− while switching on** for rescue mode —
the official M-VAVE firmware (or any hub firmware) installs from there.

## Controls

Same as REMOTEFM1.md. **BUBBLES**: colour-coded twinkles ride both
lines (height pitch, size velocity/decay, colour wave family, gold =
shimmer); key presses pop them in SEQ / RANDOM / ALL / NEAREST mode
(BUBBLE knob page density/twinkle/size/mode, ARP hold randomizes
bubbles only, presets/algorithm/grow generate and evolve them).
**WORD MODE** (ENV hold): type letters to spell a word (12 max, family
colours), PLAY loops it as a letter-sound phrase with twinkles, SAVE/
SEQ tap save/recall word slots named by the word, SEL tap cycles
preset words HELLO/MUSIC/TOKYO/JIMMY/BLENDER/BUBBLE/LINEBOX/SUSHI,
ARP tap backspace, FX tap clear. **Alphabet keys** generate complex pattern sounds by
waveform family — SINE cyan (A E I O U), TRI green (B D G J L P V Y), SAW
amber (C F K M R T X), SQUARE magenta (H N Q S W Z), LINE pale gold (heart)
— glyph strokes shape PWM/fold/tilt/filter/decay plus an arp figure;
header names the sound (e.g. K-SAW). **SAVE hold** stores the letter sound
in an 8-slot library, **SEQ hold** recalls/uses it. **SEL hold** = 4×4
GRID mode (4 beats × ACCENT/HARM/BASS/DRUM lanes, cell level 0–3 density;
first 16 keys are pads, knobs navigate/level/mute, ARP randomize, FX
clear, SAVE/SEQ tap grid slots, ENV row mute; grid plays locked with the
line, presets carry grids, GROW mutates a grid cell per bar unless toggled
off with HOME tap in grid). **WAVE knob page** (EDIT tap cycles
LINE/WAVE/SYNTH/GROOVE/FUN): MORPH sine→tri→saw→square→drawn-line, PWM,
FOLD, TILT. Melody segments pitch-coloured, timbre line/scope/letter in
family colour, slot chips coloured. 0.2 core unchanged: melody line =
sequence (height pitch, x step, branch harmony, node types, playhead),
timbre line = voice + oscilloscope, EDIT hold node editing, FX tap/hold
randomize melody/timbre, ALGORITHM full re-roll, LFO hold GROW/freeze,
SEL tap RANDOM SWITCH FREE/LOCK/MUTATE/KEY, HOME hold scale, PRESETS 8
lines+grids, SAVE/SEQ tap 8 line+grid slots, GLO MIX/SPLIT/DRUMS/SYNTH,
ENV drums. MIDI in ch1: CC20–40 as 0.2 plus CC41 PWM, CC42 fold, CC43
tilt, CC44 family zones, CC45 library recall, CC46 grid randomize, CC47
grid mode, CC48 grow-grid, CC49 grid clear, CC50 save sound, CC51–54 bubble
density/twinkle/size/mode, CC55 randomize bubbles, CC56 pop bubbles,
CC57 word mode, CC58 word play, CC59 word presets, CC60 save word,
CC61 word recall; PC 0–7
presets; clock/transport follow. MIDI out: melody/harmony/keys/twinkles/word ch1,
bass ch2, drums ch10. Full map and Koala steps in REMOTEFM1.md.

## Licence

GPL-3.0-only (Dinghy/Felucca lineage). Source in `dinghy/` and `rfm1/`
must accompany any sharing. Untested on real FM-1 hardware — first flash
is the first hardware test.
