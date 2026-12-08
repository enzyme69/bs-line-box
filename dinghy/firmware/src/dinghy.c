/* SPDX-License-Identifier: GPL-3.0-only */
/* BS Line Box 0.4: Jimmy's Gakken electronic-box idea as an FM-1 firmware,
 * built on Dinghy (which stands on Felucca by Leo Kuroshita, Hügelton
 * Instruments, with SLOOP's platform).
 *
 * 0.1: keys drew random line patterns and the pattern became a synth patch.
 * Jimmy: "can you make a version where the random lines actually correspond
 * to the output synth? so there will be edit mode, randomize, then algorithm
 * can grow lines and tweak the synth... the synth becomes melody, output can
 * be more random and fun". So in 0.2 the lines literally ARE the output.
 * 0.3 (Jimmy: "typed alphabet keys can generate complex pattern sound,
 * saw, sine, tris, square, can be saved and used; grid 4x4 make patterns
 * can be saved; knob adjust the wave further; add colors to the keys
 * pattern"): each letter key has a waveform family (sine/tri/saw/square,
 * 0.4 (Jimmy: "each lines can have bubbles and each bubbles correspond
 * to sound twinkles, and when key presse, the each bubbles make unique
 * sound, can be randomized selected, color coded" + "make 'word' from
 * letter pressed saveable?"): colour-coded BUBBLES ride both lines
 * (plus floaters); each bubble is a unique twinkle (height = pitch,
 * size = velocity/decay, colour = wave family, seed = harmonic recipe).
 * Key presses pop bubbles in SEQUENCE / RANDOM SELECT / ALL / NEAREST
 * modes (BUBBLE knob page: density/twinkle/size/mode; ARP hold or CC55
 * randomizes bubbles only). PRESETS and ALGORITHM generate bubble
 * constellations, GROW grows/drifts/merges/splits bubbles. WORD MODE
 * (ENV hold): typed letters spell a savable word (up to 12), PLAY plays
 * it as a looping letter-sound phrase with family-colour twinkles,
 * SAVE/SEQ tap save/recall word slots, SEL tap cycles preset words
 * (HELLO MUSIC TOKYO JIMMY BLENDER BUBBLE LINEBOX SUSHI), ARP tap
 * backspace, FX tap clear. CC51-61: bubble density/twinkle/size/mode,
 * randomize/trigger bubbles, word mode/play/preset/save/recall.
 * colour-coded) whose glyph strokes shape PWM/fold/tilt/filter/arp;
 * SAVE hold stores the letter sound in an 8-slot library (SEQ hold
 * recalls/uses it, name like K-SAW-3). A 4x4 GRID (SEL hold: 4 beats x
 * ACCENT/HARM/BASS/DRUM lanes, cell level = density 0..3) plays locked
 * with the line, with its own saved slots + presets. WAVE knob page:
 * MORPH sine->tri->saw->square->drawn-line, PWM, FOLD, TILT. Melody
 * segments, timbre line, grid rows and slot chips are colour-coded:
 *
 *   MELODY LINE (amber, thick) -- the sequence you hear, left to right:
 *     node height    pitch (quantized to the selected scale, F root)
 *     node x         step in the bar (16 steps); spacing = rhythm/duration
 *     segment slope  glide amount on GLIDE nodes (steeper = longer glide)
 *     branch line    harmony note (branch pitch drawn as a pink spur)
 *     node type      NOTE / REST / TIE / ACCENT / GLIDE / LOOP (retrigger)
 *     intersections  accent + electronic-box drum click
 *     PLAY           auto-plays the line; a playhead travels along it and
 *                    the sounding node lights up: what you see is what
 *                    you hear. Melody notes go out on MIDI ch1.
 *   TIMBRE LINE (cyan, thin, behind) -- the synth voice:
 *     node heights   oscillator wavetable (128 samples); a live
 *                    oscilloscope trace at the bottom of the stage shows
 *                    the actual output waveform matching the line shape
 *     zigzag/travel  brightness + noise; angles filter cutoff/resonance;
 *     first/mean height attack/decay; loops echo; spread detune.
 *
 *   EDIT hold      EDIT MODE: KNOB1 select node, KNOB2 pitch (preview),
 *                  KNOB3 time position, KNOB4 node type; ARP add node,
 *                  SEQ delete node, FX randomize selected node, SEL cycle
 *                  scale. Editing while playing changes the melody live.
 *                  EDIT tap cycles knob pages LINE/SYNTH/GROOVE/FUN.
 *   FX tap         RANDOMIZE MELODY only (timbre untouched)
 *   FX hold        RANDOMIZE TIMBRE only (melody untouched)
 *   ALGORITHM enc  full re-roll: new melody + new timbre + synth tweaks
 *   LFO hold       ALGORITHM GROW on/off: each bar the algorithm grows the
 *                  line (adds nodes/branches/ornaments, call-and-response
 *                  phrase copies, type flips) and drifts the synth
 *                  (filter/wave/echo/noise, readouts on screen). Press
 *                  again to freeze the grown line, then SAVE it.
 *   LFO tap        WEIRD extreme mutation.  HOME hold: cycle scale.
 *   SEL            RANDOM SWITCH FREE/LOCK/MUTATE/KEY for key presses.
 *   SAVE / SEQ     8 slots storing full line + timbre + scale + tweaks.
 *   PRESETS enc    8 curated melodic lines (ARP steps back).
 *   GLO            MIX / SPLIT (drums L, synth R) / DRUMS / SYNTH (Koala).
 *   ENV drums, HOME reset knobs, REC tap tempo, SELECT tempo, OCT octave.
 *   FUN page knobs: GROW rate / PROBability / OCTave-jump chance / HUManize.
 *
 *   MIDI in ch1: notes play + switch behaviour (key = note % 27);
 *     CC20 wild CC21 mutate CC22 density CC23 wave CC24 filter CC25 decay
 *     CC26 noise CC27 harmony CC28 echo CC29 swing CC30 output zones
 *     CC31 play/stop CC32 switch zones CC33 grow on/off CC34 randomize
 *     (zones: melody/timbre/full) CC35 probability CC36 scale zones
 *     CC37 grow rate CC38 octave-jump CC39 humanize CC40 edit toggle;
 *     PC 0..7 presets; clock/start/stop follow host (SYNC AUTO).
 *   MIDI out: melody+harmony+keys ch1, bass ch2, drums ch10.
 *
 * Integers only, no float, no 64-bit division (the chip's rules). */
#include <stdint.h>
static void app_idle(void);
static void clock_rt(uint32_t st);
#define APP_NAME "BS LINE BOX"
#define CV_MAX (240u * 192u)
#define LCD_IDLE app_idle
#define MIDI_RT_HOOK(st) clock_rt(st)
#define STORE_MAGIC 0x4C424C58u   /* "LBLX": BS Line Box's own store */
#define LCD_MIRROR 1
#include "platform.c"

#define RGB565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
static const char QWERTY_KEYS[28] = "QWERTYUIOPASDFGHJKLZXCVBNM";
/* 5x7 letter glyphs A-Z + heart: the skeleton each key's line grows from */
static const uint8_t GLYPH[27][7] = {
{14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
{30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
{14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
{7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
{15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
{17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,10,4,4,4,10,17},
{17,10,4,4,4,4,4},{31,1,2,4,8,16,31},{10,31,31,31,14,4,0}};
/* scales (F root): major pentatonic, major, minor pentatonic, hijaz */
static const int8_t SCALES[4][7] = {
    {0, 2, 4, 7, 9, 0, 0}, {0, 2, 4, 5, 7, 9, 11},
    {0, 3, 5, 7, 10, 0, 0}, {0, 1, 4, 5, 7, 8, 10}};
static const uint8_t SCALE_LEN[4] = {5, 7, 5, 7};
static const char *const SCALE_NAME[4] = {"F-PENT", "F-MAJ", "F-MINP", "HIJAZ"};
#define NN 24u          /* melody node cap (growth prunes gracefully) */
#define BN 28u          /* bubble cap (node bubbles + floaters) */
#define WORD_MAX 12u
#define TN 14u          /* timbre node cap */
enum { NT_NOTE = 0, NT_REST, NT_TIE, NT_ACCENT, NT_GLIDE, NT_LOOP };
static const char *const NT_NAME[6] = {"NOTE", "REST", "TIE", "ACCENT", "GLIDE", "LOOP"};
/* 0.3 alphabet wave families: 0 sine 1 tri 2 saw 3 square (4 = drawn line) */
enum { WF_SINE = 0, WF_TRI, WF_SAW, WF_SQUARE, WF_LINE };
static const char *const WAVE_NAME[5] = {"SINE", "TRI", "SAW", "SQUARE", "LINE"};
/* by alphabet A..Z: vowels sine, soft consonants tri, edgy saw, blocky square */
static const uint8_t LETTER_FAMILY[26] = {
    0,1,2,1,0,2,1,3,0,1,2,1,2,3,0,1,3,2,3,2,0,1,3,2,1,3};
static uint32_t letter_family(uint32_t key)
{
    if (key >= 26u) return WF_LINE;
    return LETTER_FAMILY[(uint32_t)(QWERTY_KEYS[key] - 'A')];
}
static uint16_t family_colour(uint32_t fam)
{
    switch (fam) {
    case WF_SINE: return RGB565(80, 220, 255);     /* cyan */
    case WF_TRI: return RGB565(110, 255, 150);     /* green */
    case WF_SAW: return RGB565(255, 170, 50);      /* amber/orange */
    case WF_SQUARE: return RGB565(255, 90, 200);   /* magenta/pink */
    default: return RGB565(255, 240, 170);         /* pale gold: drawn line */
    }
}
/* 4x4 grid presets: rows ACCENT/HARM/BASS/DRUM, cols = 4 beats,
 * cell level 0 off, 1 on-beat, 2 beat+offbeat, 3 every 16th */
static const uint8_t GRID_PRESETS[8][16] = {
    {2,0,1,0, 0,1,0,1, 2,0,1,0, 2,1,2,1},
    {1,0,0,2, 0,0,1,0, 1,0,2,0, 2,0,2,1},
    {3,0,2,0, 1,0,1,2, 2,2,0,1, 2,1,2,3},
    {0,0,2,0, 1,0,0,0, 1,0,0,2, 1,0,2,0},
    {2,2,1,2, 0,2,0,2, 3,0,2,0, 2,3,2,3},
    {1,0,1,0, 2,0,1,0, 0,2,0,2, 2,0,1,2},
    {2,0,2,1, 0,1,0,2, 2,0,1,1, 2,1,2,2},
    {3,2,3,2, 2,1,2,1, 3,0,3,2, 3,3,3,3}};

/* ---- settings: first 184 bytes keep the 0.1 layout exactly (migration);
 * 0.2 appends after it. Offsets (harness reads these):
 *   0 oct 1 ver 2 mode 3 tempo 4 page 5 outmode 6 preset 7 slotcur
 *   8 density 9 wild 10 mutstep 11 bright 12 waveblend 13 filter 14 decay
 *   15 noise 16 arpamt 17 echo 18 swing 19 drums 20 curkey
 *   24 cur_seed(u32) 28 key_seed[27] 136 slot_seed[8] 168 slot_key[8]
 *   176 slot_valid[8] | 184 timbre_seed(u32) 188 scale 189 prob
 *   190 growrate 191 octjump 192 humanize 193 cursor 196 drift[4] (i8)
 *   200 mel_n 204 mel_x[24] 228 mel_y[24] 252 mel_type[24]
 *   276 mel_branch[24] 300 slot[8] x 140 B: +0 valid +1 n +2 scale +3 key
 *   +4 timbre_seed +8 x[24] +32 y[24] +56 type[24] +80 branch[24]
 *   +104 drift[4] +108 prob +109 octjump +110 humanize +111 tim_n
 *   +112 tim_x[14] +126 tim_y[14] | 1420 tim_n 1424 tim_x[14] 1438 tim_y[14]
 *   0.2 total 1452 bytes. 0.3 appends: 1452 pwm 1453 fold 1454 tilt
 *   1455 voice_family 1456 voice_letter 1457 grid_cursor 1458 grid_mute
 *   1459 grow_grid 1460 lib_cur 1461 grid_cur 1464 grid[16]
 *   1480 grid_slot_valid[8] 1488 grid_slot[8][16] 1616 slot_grid[8][16]
 *   1744 lib[8] x 44 B: +0 valid +1 letter +2 family +3 morph +4 pwm
 *   +5 fold +6 tilt +7 filter +8 decay +9 noise +10 tim_n +12 seed(u32)
 *   +16 tim_x[14] +30 tim_y[14] | 0.3 total 2096 bytes.
 * 0.4 appends: 2096 bub_density 2097 bub_mix 2098 bub_size
 * 2099 bub_mode_val 2100 word_len 2101 word_cur 2102 word_preset
 * 2103 bub_n 2104 bub_seed(u32) 2108 word[12]
 * 2120 word_slot[8] x 16 B: +0 valid +1 len +2 keys[12]
 * 2248 bub_x[28] 2276 bub_y[28] 2304 bub_r[28] 2332 bub_family[28]
 * 2360 slot_bub[8] x 112 B: +0 x[28] +28 y[28] +56 r[28] +84 family[28]
 * | total 3256 bytes. ---- */
#define SET_VER 4u
#define SET_V3_SIZE 2096u
#define SET_OLD_SIZE 184u
#define SET_V2_SIZE 1452u
static struct {
    uint8_t oct, ver, mode, tempo, page, outmode, preset, slotcur;
    uint8_t density, wild, mutstep, bright;
    uint8_t waveblend, filter, decay, noise;
    uint8_t arpamt, echo, swing, drums;
    uint8_t curkey, pad0, pad1, pad2;
    uint32_t cur_seed;
    uint32_t key_seed[27];
    uint32_t slot_seed[8];
    uint8_t slot_key[8];
    uint8_t slot_valid[8];
    /* 0.2 additions */
    uint32_t timbre_seed;
    uint8_t scale, prob, growrate, octjump;
    uint8_t humanize, cursor, pad3, pad4;
    int8_t drift[4];                    /* filter, wave, echo, noise */
    uint8_t mel_n, pad5, pad6, pad7;
    uint8_t mel_x[NN], mel_y[NN], mel_type[NN];
    int8_t mel_branch[NN];
    struct {
        uint8_t valid, n, scale, key;
        uint32_t timbre_seed;
        uint8_t x[NN], y[NN], type[NN];
        int8_t branch[NN];
        int8_t drift[4];
        uint8_t prob, octjump, humanize, tim_n;
        uint8_t tim_x[TN], tim_y[TN];
    } slot[8];
    uint8_t tim_n, pad8, pad9, pad10;
    uint8_t tim_x[TN], tim_y[TN];
    /* 0.3 additions */
    uint8_t pwm, fold, tilt, voice_family;
    uint8_t voice_letter, grid_cursor, grid_mute, grow_grid;
    uint8_t lib_cur, grid_cur, pad11, pad12;
    uint8_t grid[16];
    uint8_t grid_slot_valid[8];
    uint8_t grid_slot[8][16];
    uint8_t slot_grid[8][16];
    struct {
        uint8_t valid, letter, family, morph;
        uint8_t pwm, fold, tilt, filter;
        uint8_t decay, noise, tim_n, pad;
        uint32_t seed;
        uint8_t tim_x[TN], tim_y[TN];
    } lib[8];
    /* 0.4 additions: bubbles + word */
    uint8_t bub_density, bub_mix, bub_size, bub_mode_val;
    uint8_t word_len, word_cur, word_preset, bub_n;
    uint32_t bub_seed;
    uint8_t word[WORD_MAX];
    struct { uint8_t valid, len, keys[WORD_MAX], pad[2]; } word_slot[8];
    uint8_t bub_x[BN], bub_y[BN], bub_r[BN], bub_family[BN];
    struct { uint8_t x[BN], y[BN], r[BN], family[BN]; } slot_bub[8];
} set;
static void set_check(void)
{
    if ((int8_t)set.oct < -2 || (int8_t)set.oct > 2) set.oct = 0;
    if (set.mode > 3u) set.mode = 0;
    if (set.tempo < 50u || set.tempo > 180u) set.tempo = 112;
    if (set.page > 5u) set.page = 0;
    if (set.outmode > 3u) set.outmode = 0;
    if (set.preset > 7u) set.preset = 0;
    if (set.slotcur > 7u) set.slotcur = 0;
    if (set.density > 100u) set.density = 55;
    if (set.wild > 100u) set.wild = 55;
    if (set.mutstep > 100u) set.mutstep = 35;
    if (set.bright > 100u) set.bright = 55;
    if (set.waveblend > 100u) set.waveblend = 50;
    if (set.filter > 100u) set.filter = 55;
    if (set.decay > 100u) set.decay = 55;
    if (set.noise > 100u) set.noise = 45;
    if (set.arpamt > 100u) set.arpamt = 55;
    if (set.echo > 100u) set.echo = 40;
    if (set.swing > 80u) set.swing = 12;
    set.drums &= 1u;
    if (set.curkey > 26u) set.curkey = 0;
    if (set.scale > 3u) set.scale = 0;
    if (set.prob > 100u) set.prob = 92;
    if (set.growrate > 100u) set.growrate = 55;
    if (set.octjump > 100u) set.octjump = 8;
    if (set.humanize > 100u) set.humanize = 25;
    if (set.cursor >= NN) set.cursor = 0;
    {
        uint32_t i;
        for (i = 0; i < 4u; i++)
            if (set.drift[i] < -40 || set.drift[i] > 40) set.drift[i] = 0;
    }
    if (set.mel_n > NN) set.mel_n = 0;
    if (set.tim_n > TN) set.tim_n = 0;
    if (set.pwm > 100u) set.pwm = 50;
    if (set.fold > 100u) set.fold = 0;
    if (set.tilt > 100u) set.tilt = 50;
    if (set.voice_family > 4u) set.voice_family = 2;
    if (set.voice_letter > 26u) set.voice_letter = 12;
    if (set.grid_cursor > 15u) set.grid_cursor = 0;
    set.grid_mute &= 15u;
    set.grow_grid &= 1u;
    if (set.lib_cur > 7u) set.lib_cur = 0;
    if (set.grid_cur > 7u) set.grid_cur = 0;
    {
        uint32_t i, j;
        for (i = 0; i < 16u; i++) if (set.grid[i] > 3u) set.grid[i] = 0;
        for (i = 0; i < 8u; i++) {
            for (j = 0; j < 16u; j++) {
                if (set.grid_slot[i][j] > 3u) set.grid_slot[i][j] = 0;
                if (set.slot_grid[i][j] > 3u) set.slot_grid[i][j] = 0;
            }
            if (set.lib[i].family > 4u || set.lib[i].letter > 26u ||
                set.lib[i].tim_n > TN) set.lib[i].valid = 0;
        }
    }
    if (set.bub_density > 100u) set.bub_density = 55;
    if (set.bub_mix > 100u) set.bub_mix = 65;
    if (set.bub_size > 100u) set.bub_size = 55;
    if (set.bub_mode_val > 100u) set.bub_mode_val = 0;
    if (set.word_len > WORD_MAX) set.word_len = 0;
    if (set.word_cur > 7u) set.word_cur = 0;
    if (set.word_preset > 7u) set.word_preset = 0;
    if (set.bub_n > BN) set.bub_n = 0;
    {
        uint32_t i, j;
        for (i = 0; i < WORD_MAX; i++)
            if (set.word[i] > 25u) set.word[i] = 10;
        for (i = 0; i < 8u; i++) {
            if (set.word_slot[i].len > WORD_MAX) set.word_slot[i].valid = 0;
            for (j = 0; j < WORD_MAX; j++)
                if (set.word_slot[i].keys[j] > 25u) set.word_slot[i].keys[j] = 10;
            for (j = 0; j < BN; j++) {
                if (set.slot_bub[i].r[j] > 12u) set.slot_bub[i].r[j] = 5;
                if (set.slot_bub[i].family[j] > 4u) set.slot_bub[i].family[j] = 0;
            }
        }
        for (i = 0; i < BN; i++) {
            if (set.bub_r[i] > 12u) set.bub_r[i] = 5;
            if (set.bub_family[i] > 4u) set.bub_family[i] = 0;
        }
    }
}
static void set_defaults(void)
{
    uint32_t i;
    set.oct = 0; set.ver = SET_VER; set.mode = 0; set.tempo = 112;
    set.page = 0; set.outmode = 0; set.preset = 0; set.slotcur = 0;
    set.density = 55; set.wild = 55; set.mutstep = 35; set.bright = 55;
    set.waveblend = 50; set.filter = 55; set.decay = 55; set.noise = 45;
    set.arpamt = 55; set.echo = 40; set.swing = 12; set.drums = 1;
    set.curkey = 12; set.pad0 = set.pad1 = set.pad2 = 0;
    set.cur_seed = 0x1B2C3D4Eu;
    for (i = 0; i < 27u; i++) set.key_seed[i] = 0;
    for (i = 0; i < 8u; i++) {
        set.slot_seed[i] = 0; set.slot_key[i] = 0; set.slot_valid[i] = 0;
        set.slot[i].valid = 0; set.slot[i].n = 0;
    }
    set.timbre_seed = 0x71B2C3D4u;
    set.scale = 0; set.prob = 92; set.growrate = 55; set.octjump = 8;
    set.humanize = 25; set.cursor = 0; set.pad3 = set.pad4 = 0;
    for (i = 0; i < 4u; i++) set.drift[i] = 0;
    set.mel_n = 0; set.pad5 = set.pad6 = set.pad7 = 0;
    set.tim_n = 0; set.pad8 = set.pad9 = set.pad10 = 0;
    set.pwm = 50; set.fold = 0; set.tilt = 50;
    set.voice_letter = 12;                     /* D */
    set.voice_family = (uint8_t)letter_family(12);
    set.waveblend = 25;                        /* tri centre for D */
    set.grid_cursor = 0; set.grid_mute = 0; set.grow_grid = 1;
    set.lib_cur = 0; set.grid_cur = 0; set.pad11 = set.pad12 = 0;
    for (i = 0; i < 16u; i++) set.grid[i] = GRID_PRESETS[0][i];
    for (i = 0; i < 8u; i++) {
        uint32_t j;
        set.grid_slot_valid[i] = 0;
        set.lib[i].valid = 0; set.lib[i].tim_n = 0;
        for (j = 0; j < 16u; j++) {
            set.grid_slot[i][j] = 0;
            set.slot_grid[i][j] = GRID_PRESETS[0][j];
        }
    }
    set.bub_density = 55; set.bub_mix = 65; set.bub_size = 55;
    set.bub_mode_val = 0;                      /* SEQUENCE */
    set.word_len = 5;                          /* HELLO */
    set.word[0] = 15; set.word[1] = 2; set.word[2] = 18;
    set.word[3] = 18; set.word[4] = 8;
    set.word_cur = 0; set.word_preset = 0; set.bub_n = 0;
    set.bub_seed = 0xB0BB1E5u;
    for (i = 0; i < 8u; i++) set.word_slot[i].valid = 0;
}

/* ---- the two lines ---- */
static struct {                     /* MELODY line: the sequence */
    uint8_t n;
    int16_t x[NN], y[NN];
    uint8_t type[NN];
    int8_t branch[NN];
    uint16_t tag[NN];
    uint8_t step[NN];
    int8_t deg[NN];
    uint16_t accent_mask;           /* steps where segments intersect */
    uint32_t seed;
    uint16_t id;                    /* LINE-#### */
} mel;
static struct {                     /* TIMBRE line: the voice (pat = 0.1 name) */
    uint8_t n, loops, zig;
    int16_t x[TN], y[TN];
    uint8_t chord_a[10], chord_b[10], nchord;
    uint16_t loop_mask;
    uint32_t seed;
    int16_t table[128];
    uint8_t noise_amt, cutoff, reso, attack, decay_sh, detune, echo_mul;
} pat;
static volatile uint32_t par_outmode, par_drums = 1;
static volatile uint32_t par_waveblend = 50, par_filter = 55, par_decay = 55;
static volatile uint32_t par_noise = 45, par_arpamt = 55, par_echo = 40, par_swing = 12;
static volatile uint32_t par_bright = 55;
static volatile uint32_t par_prob = 92, par_octjump = 8, par_humanize = 25;
static volatile uint32_t par_pwm = 50, par_fold = 0, par_tilt = 50, par_family = 2;
static volatile uint32_t par_bub_mix = 65, par_bub_size = 55;
static uint32_t grid_on;
static volatile int32_t par_drift[4];
static void par_sync(void)
{
    uint32_t i;
    par_outmode = set.outmode; par_drums = set.drums;
    par_waveblend = set.waveblend; par_filter = set.filter; par_decay = set.decay;
    par_noise = set.noise; par_arpamt = set.arpamt; par_echo = set.echo;
    par_swing = set.swing; par_bright = set.bright;
    par_prob = set.prob; par_octjump = set.octjump; par_humanize = set.humanize;
    par_pwm = set.pwm; par_fold = set.fold; par_tilt = set.tilt;
    par_family = set.voice_family;
    par_bub_mix = set.bub_mix; par_bub_size = set.bub_size;
    for (i = 0; i < 4u; i++) par_drift[i] = set.drift[i];
}
static uint32_t hash32(uint32_t a, uint32_t b)
{
    uint32_t x = a * 2654435761u ^ b * 40503u ^ 0x9E3779B9u;
    x ^= x >> 13; x *= 0x5BD1E995u; x ^= x >> 15;
    return x;
}
static uint32_t prng_state;
static uint32_t prng(void)
{
    prng_state ^= prng_state << 13;
    prng_state ^= prng_state >> 17;
    prng_state ^= prng_state << 5;
    return prng_state;
}
static int32_t prange(int32_t amp)
{
    return amp <= 0 ? 0 : (int32_t)(prng() % (uint32_t)(2 * amp + 1)) - amp;
}
static int32_t clampi(int32_t v, int32_t lo, int32_t hi)
{ return v < lo ? lo : v > hi ? hi : v; }

/* melody geometry <-> music */
static uint32_t node_step(int32_t x)
{ return (uint32_t)clampi((x - 10) * 16 / 221, 0, 15); }
static int32_t step_x(uint32_t s) { return 10 + (int32_t)s * 221 / 16 + 6; }
static int32_t deg_from_y(int32_t y)
{ return clampi((120 - y) * 12 / 110, 0, 12); }
static int32_t y_from_deg(int32_t d)
{ return 120 - clampi(d, 0, 12) * 110 / 12; }
static uint32_t deg_note(int32_t deg)
{
    int32_t len = SCALE_LEN[set.scale], oct = 0;
    while (deg < 0) { deg += len; oct--; }
    while (deg >= len) { deg -= len; oct++; }
    return (uint32_t)(53 + (int32_t)(int8_t)set.oct * 12 + oct * 12 +
                      SCALES[set.scale][deg]);
}
static uint16_t next_tag = 1;
static void mel_sort(void)
{
    uint32_t i, j;
    for (i = 1; i < mel.n; i++)
        for (j = i; j > 0u && mel.x[j] < mel.x[j - 1u]; j--) {
            int16_t tx = mel.x[j], ty = mel.y[j];
            uint8_t tt = mel.type[j];
            int8_t tb = mel.branch[j];
            uint16_t tg = mel.tag[j];
            mel.x[j] = mel.x[j - 1u]; mel.y[j] = mel.y[j - 1u];
            mel.type[j] = mel.type[j - 1u]; mel.branch[j] = mel.branch[j - 1u];
            mel.tag[j] = mel.tag[j - 1u];
            mel.x[j - 1u] = tx; mel.y[j - 1u] = ty;
            mel.type[j - 1u] = tt; mel.branch[j - 1u] = tb; mel.tag[j - 1u] = tg;
        }
}
static void mel_derive(void)
{
    uint32_t i, j;
    uint32_t idh = mel.seed ^ pat.seed ^ 0x51AB3C7Du;
    mel_sort();
    mel.accent_mask = 0;
    for (i = 0; i < mel.n; i++) {
        idh = hash32(idh, (uint32_t)(mel.x[i] * 256 + mel.y[i]) ^
                          (uint32_t)mel.type[i] * 977u);
        mel.step[i] = (uint8_t)node_step(mel.x[i]);
        mel.deg[i] = (int8_t)deg_from_y(mel.y[i]);
        if (mel.type[i] == NT_ACCENT)
            mel.accent_mask |= (uint16_t)(1u << mel.step[i]);
    }
    mel.id = (uint16_t)(idh % 10000u);
    for (i = 0; i + 1u < mel.n; i++)            /* intersections = accent */
        for (j = i + 2u; j + 1u < mel.n; j++) {
            int32_t ax = mel.x[i], ay = mel.y[i], bx = mel.x[i + 1], by = mel.y[i + 1];
            int32_t cx = mel.x[j], cy = mel.y[j], dx2 = mel.x[j + 1], dy2 = mel.y[j + 1];
            int32_t d1 = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            int32_t d2 = (bx - ax) * (dy2 - ay) - (by - ay) * (dx2 - ax);
            int32_t d3 = (dx2 - cx) * (ay - cy) - (dy2 - cy) * (ax - cx);
            int32_t d4 = (dx2 - cx) * (by - cy) - (dy2 - cy) * (bx - cx);
            if (((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0))) {
                uint32_t step = node_step((ax + bx) / 2);
                mel.accent_mask |= (uint16_t)(1u << step);
            }
        }
}
static void tim_derive(void)
{
    uint32_t i;
    int32_t travel = 0, slope_sum = 0, slope_var = 0, ymin = 999, ymax = -999, ysum = 0;
    pat.zig = 0;
    for (i = 0; i < pat.n; i++) {
        if (pat.y[i] < ymin) ymin = pat.y[i];
        if (pat.y[i] > ymax) ymax = pat.y[i];
        ysum += pat.y[i];
        if (i) {
            int32_t dy = pat.y[i] - pat.y[i - 1], dx = pat.x[i] - pat.x[i - 1];
            int32_t ady = dy < 0 ? -dy : dy, adx = dx < 0 ? -dx : dx;
            int32_t slope = ady * 16 / (adx + 8);
            travel += ady;
            slope_sum += slope;
            slope_var += slope * slope;
            if (i > 1u) {
                int32_t pdy = pat.y[i - 1] - pat.y[i - 2];
                if ((dy > 2 && pdy < -2) || (dy < -2 && pdy > 2)) pat.zig++;
            }
        }
    }
    {                                           /* wavetable = line heights */
        int32_t peak = 1, mean = 0;
        for (i = 0; i < 128u; i++) {
            uint32_t pos = i * (pat.n - 1u) * 16u / 127u;
            uint32_t idx = pos >> 4, frac = pos & 15u;
            int32_t a = 72 - pat.y[idx];
            int32_t b = 72 - pat.y[idx + 1u < pat.n ? idx + 1u : idx];
            int32_t v = a + (b - a) * (int32_t)frac / 16;
            pat.table[i] = (int16_t)(v * 300);
            mean += pat.table[i];
        }
        mean /= 128;
        for (i = 0; i < 128u; i++) {
            int32_t v = pat.table[i] - mean;
            int32_t av = v < 0 ? -v : v;
            pat.table[i] = (int16_t)v;
            if (av > peak) peak = av;
        }
        for (i = 0; i < 128u; i++)
            pat.table[i] = (int16_t)(pat.table[i] * 24000 / peak);
    }
    pat.noise_amt = (uint8_t)clampi(pat.zig * 11 + travel / 22, 0, 100);
    {
        int32_t mean_slope = pat.n > 1u ? slope_sum / (int32_t)(pat.n - 1u) : 0;
        int32_t var = pat.n > 1u ? slope_var / (int32_t)(pat.n - 1u) - mean_slope * mean_slope : 0;
        pat.cutoff = (uint8_t)clampi(18 + mean_slope * 3, 5, 100);
        pat.reso = (uint8_t)clampi(var / 6, 0, 100);
    }
    pat.attack = (uint8_t)clampi(110 - pat.y[0], 8, 110);
    pat.decay_sh = (uint8_t)clampi(4 + (ysum / (int32_t)pat.n) / 16, 4, 12);
    pat.detune = (uint8_t)clampi((ymax - ymin) * 100 / 120, 0, 100);
    pat.loops = 0;
    for (i = 0; i < pat.n; i++) if (pat.loop_mask >> i & 1u) pat.loops++;
    pat.echo_mul = (uint8_t)clampi(35 + pat.loops * 22, 35, 160);
}
static uint8_t roll_type(int first)
{
    uint32_t r = prng() % 100u;
    if (first) return r < 18u ? NT_ACCENT : NT_NOTE;
    if (r < 58u) return NT_NOTE;
    if (r < 68u) return NT_ACCENT;
    if (r < 76u) return NT_GLIDE;
    if (r < 83u) return NT_REST;
    if (r < 89u) return NT_LOOP;
    if (r < 94u) return NT_TIE;
    return NT_NOTE;
}
static void mel_generate(uint32_t seed, uint32_t key)
{
    uint32_t i, li = key < 26u ? (uint32_t)(QWERTY_KEYS[key] - 'A') : 26u;
    uint8_t pts_y[35];
    uint32_t npts = 0, r, c;
    int32_t jit = (int32_t)set.wild * 11 / 10;
    mel.seed = seed;
    prng_state = seed ? seed : 0x1234567u;
    mel.n = (uint8_t)(6u + set.density * 10u / 100u);
    for (r = 0; r < 7u; r++)
        for (c = 0; c < 5u; c++)
            if (GLYPH[li][r] >> (4u - c) & 1u) pts_y[npts++] = (uint8_t)r;
    for (i = 0; i < mel.n; i++) {
        uint32_t pi = npts ? i * npts / mel.n : 0;
        int32_t sx = 14 + (int32_t)(i * 212u / (mel.n - 1u)) + prange(jit / 3);
        int32_t sy = 16 + (int32_t)pts_y[pi] * 15 + prange(jit * 3 / 4);
        if (set.wild > 60u && (prng() % 100u) < set.wild - 55u)
            sy = 12 + (int32_t)(prng() % 104u);
        mel.x[i] = (int16_t)clampi(sx, 10, 230);
        mel.y[i] = (int16_t)clampi(sy, 10, 120);
        mel.type[i] = roll_type(i == 0u);
        mel.branch[i] = (prng() % 100u < 26u) ?
            (int8_t)((prng() & 1u) ? 2 : 4) : 0;
        mel.tag[i] = next_tag++;
    }
    mel_derive();
}
static void tim_generate(uint32_t seed, uint32_t key)
{
    uint32_t i, li = key < 26u ? (uint32_t)(QWERTY_KEYS[key] - 'A') : 26u;
    uint8_t pts_x[35], pts_y[35];
    uint32_t npts = 0, r, c;
    int32_t jit = (int32_t)set.wild * 11 / 10;
    pat.seed = seed;
    prng_state = seed ? seed : 0x7654321u;
    pat.n = (uint8_t)(6u + set.density * 8u / 100u);
    for (r = 0; r < 7u; r++)
        for (c = 0; c < 5u; c++)
            if (GLYPH[li][r] >> (4u - c) & 1u) {
                pts_x[npts] = (uint8_t)c; pts_y[npts] = (uint8_t)r; npts++;
            }
    for (i = 0; i < pat.n; i++) {
        uint32_t pi = npts ? i * npts / pat.n : 0;
        int32_t sx = 52 + (int32_t)pts_x[pi] * 34;
        int32_t sy = 18 + (int32_t)pts_y[pi] * 18;
        if (set.wild > 60u && (prng() % 100u) < set.wild - 55u) {
            sx = 18 + (int32_t)(prng() % 204u);
            sy = 12 + (int32_t)(prng() % 120u);
        } else {
            sx += prange(jit);
            sy += prange(jit * 3 / 4);
        }
        pat.x[i] = (int16_t)clampi(sx, 10, 230);
        pat.y[i] = (int16_t)clampi(sy, 8, 136);
    }
    pat.nchord = 0;
    for (i = 0; i + 2u < pat.n && pat.nchord < 10u; i++)
        if (prng() & 1u) {
            uint32_t b = i + 2u + (prng() & 1u);
            pat.chord_a[pat.nchord] = (uint8_t)i;
            pat.chord_b[pat.nchord] = (uint8_t)(b < pat.n ? b : pat.n - 1u);
            pat.nchord++;
        }
    pat.loop_mask = 0;
    for (i = 0; i < pat.n; i++)
        if (prng() % 100u < 16u) pat.loop_mask |= (uint16_t)(1u << i);
    tim_derive();
}

/* ---- 0.4 BUBBLES: colour-coded twinkles riding both lines ----
 * Bubble i < mel.n sits on melody node i, next pat.n on timbre nodes,
 * the rest float free (stored x/y). Height = pitch, size = velocity/
 * decay (big soft long bell, small short high ping), colour = wave
 * family (gold = special shimmer), seed = unique harmonic recipe. */
static struct {
    uint8_t x[BN], y[BN], r[BN], family[BN];
    int8_t ox[BN], oy[BN];              /* respawn offsets */
    uint32_t pop_until[BN];
    uint8_t popped[BN];
    uint32_t seed;
} bub;
static uint32_t bub_active(void)
{ return set.bub_density * BN / 100u; }
static uint32_t bub_mode(void)
{ uint32_t m = set.bub_mode_val / 25u; return m > 3u ? 3u : m; }
static const char *const BUB_MODE_NAME[4] =
    {"BUB SEQ", "BUB RANDOM", "BUB ALL", "BUB NEAREST"};
static void bubble_pos(uint32_t i, int32_t *x, int32_t *y)
{
    if (i < mel.n) { *x = mel.x[i]; *y = mel.y[i]; }
    else if (i < (uint32_t)mel.n + pat.n) {
        *x = pat.x[i - mel.n]; *y = pat.y[i - mel.n] * 124 / 144;
    } else { *x = bub.x[i]; *y = bub.y[i]; }
    *x = clampi(*x + bub.ox[i], 8, 232);
    *y = clampi(*y + bub.oy[i], 8, 120);
}
static uint32_t bubble_radius(uint32_t i)
{
    uint32_t r = bub.r[i] * (50u + par_bub_size) / 100u;
    return r < 2u ? 2u : r > 14u ? 14u : r;
}
static uint32_t bubble_note(uint32_t i)
{
    int32_t x, y;
    uint32_t note;
    bubble_pos(i, &x, &y);
    note = deg_note(deg_from_y(y) + SCALE_LEN[set.scale]);
    if (bub.r[i] <= 4u) note += 12u;    /* tiny bubble = high ping */
    return note > 100u ? 100u : note;
}
static void bubbles_generate(uint32_t seed)
{
    uint32_t i;
    bub.seed = seed ? seed : 0xB0BB1E5u;
    set.bub_seed = bub.seed;
    prng_state = bub.seed;
    for (i = 0; i < BN; i++) {
        uint32_t h = prng();
        bub.x[i] = (uint8_t)(14 + prng() % 212u);
        bub.y[i] = (uint8_t)(14 + prng() % 100u);
        bub.r[i] = (uint8_t)(3u + prng() % 8u);          /* 3..10 */
        bub.family[i] = (uint8_t)((h % 100u) < 12u ? WF_LINE : (h >> 8) % 4u);
        bub.ox[i] = (int8_t)((int32_t)(prng() % 13u) - 6);
        bub.oy[i] = (int8_t)((int32_t)(prng() % 13u) - 6);
        bub.pop_until[i] = 0;
        bub.popped[i] = 0;
    }
    set.bub_n = BN;
}
static void bubbles_to_set(void)
{
    uint32_t i;
    set.bub_seed = bub.seed;
    set.bub_n = BN;
    for (i = 0; i < BN; i++) {
        int32_t bx, by;
        bubble_pos(i, &bx, &by);        /* store actual position */
        set.bub_x[i] = (uint8_t)bx; set.bub_y[i] = (uint8_t)by;
        set.bub_r[i] = bub.r[i]; set.bub_family[i] = bub.family[i];
    }
}
static void bubbles_from_set(void)
{
    uint32_t i;
    if (set.bub_n < 3u || set.bub_n > BN) {
        bubbles_generate(hash32(mel.seed ^ pat.seed, 0xB0BBu));
        return;
    }
    bub.seed = set.bub_seed;
    for (i = 0; i < BN; i++) {
        bub.x[i] = set.bub_x[i]; bub.y[i] = set.bub_y[i];
        bub.r[i] = set.bub_r[i] ? set.bub_r[i] : 5;
        bub.family[i] = set.bub_family[i] < 5u ? set.bub_family[i] : 0;
        bub.ox[i] = 0; bub.oy[i] = 0;
        bub.pop_until[i] = 0; bub.popped[i] = 0;
    }
}
static void bubbles_drift(int32_t amp, uint32_t salt)
{
    uint32_t i;
    prng_state = hash32(bub.seed, salt ^ fm1_ms);
    for (i = 0; i < BN; i++) {
        bub.x[i] = (uint8_t)clampi(bub.x[i] + prange(amp), 10, 230);
        bub.y[i] = (uint8_t)clampi(bub.y[i] + prange(amp), 10, 118);
        bub.ox[i] = (int8_t)clampi(bub.ox[i] + prange(amp / 2), -10, 10);
        bub.oy[i] = (int8_t)clampi(bub.oy[i] + prange(amp / 2), -10, 10);
    }
}
static void pat_generate(uint32_t seed, uint32_t key)  /* both lines */
{
    mel_generate(seed, key);
    tim_generate(hash32(seed, 0x71B2C3D4u), key);
    mel_derive();
    bubbles_generate(hash32(seed, 0xB0BB1E5u));   /* new constellation */
}
static void mel_mutate(int32_t step_px, uint32_t salt)
{
    uint32_t i;
    prng_state = hash32(mel.seed, salt ^ fm1_ms);
    for (i = 0; i < mel.n; i++) {
        mel.x[i] = (int16_t)clampi(mel.x[i] + prange(step_px / 2), 10, 230);
        mel.y[i] = (int16_t)clampi(mel.y[i] + prange(step_px), 10, 120);
    }
    mel.seed = hash32(mel.seed, salt + 0x77u);
    mel_derive();
}
static void tim_mutate(int32_t step_px, uint32_t salt)
{
    uint32_t i;
    prng_state = hash32(pat.seed, salt ^ fm1_ms ^ 0x71u);
    for (i = 0; i < pat.n; i++) {
        pat.x[i] = (int16_t)clampi(pat.x[i] + prange(step_px), 10, 230);
        pat.y[i] = (int16_t)clampi(pat.y[i] + prange(step_px), 8, 136);
    }
    if ((prng() & 3u) == 0u)
        pat.loop_mask ^= (uint16_t)(1u << (prng() % pat.n));
    pat.seed = hash32(pat.seed, salt + 0x99u);
    tim_derive();
    mel_derive();
}
/* persist current lines into settings (slots/full save read from there) */
static void lines_to_set(void)
{
    uint32_t i;
    set.cur_seed = mel.seed;
    set.timbre_seed = pat.seed;
    set.mel_n = mel.n;
    for (i = 0; i < mel.n; i++) {
        set.mel_x[i] = (uint8_t)mel.x[i];
        set.mel_y[i] = (uint8_t)mel.y[i];
        set.mel_type[i] = mel.type[i];
        set.mel_branch[i] = mel.branch[i];
    }
    set.tim_n = pat.n;
    for (i = 0; i < pat.n; i++) {
        set.tim_x[i] = (uint8_t)pat.x[i];
        set.tim_y[i] = (uint8_t)pat.y[i];
    }
    bubbles_to_set();
}
static int lines_from_set(void)
{
    uint32_t i;
    if (set.mel_n < 3u || set.mel_n > NN || set.tim_n < 3u || set.tim_n > TN)
        return 0;
    mel.n = set.mel_n;
    mel.seed = set.cur_seed;
    for (i = 0; i < mel.n; i++) {
        mel.x[i] = clampi(set.mel_x[i], 10, 230);
        mel.y[i] = clampi(set.mel_y[i], 10, 120);
        mel.type[i] = set.mel_type[i] < 6u ? set.mel_type[i] : NT_NOTE;
        mel.branch[i] = set.mel_branch[i];
        mel.tag[i] = next_tag++;
    }
    pat.n = set.tim_n;
    pat.seed = set.timbre_seed;
    for (i = 0; i < pat.n; i++) {
        pat.x[i] = clampi(set.tim_x[i], 10, 230);
        pat.y[i] = clampi(set.tim_y[i], 8, 136);
    }
    pat.nchord = 0;
    pat.loop_mask = 0;
    tim_derive();
    mel_derive();
    bubbles_from_set();
    return 1;
}

/* ---- synth voices ---- */
static int32_t sine(uint32_t ph)
{
    int32_t x = (int32_t)ph >> 16, ax = x < 0 ? -x : x, y, ay;
    y = (x * (32768 - ax)) >> 13;
    ay = y < 0 ? -y : y;
    y += ((((y * ay) >> 15) - y) * 7373) >> 15;
    return y > 32767 ? 32767 : y < -32767 ? -32767 : y;
}
static const uint32_t INC_C9[12] = {
    815363807u, 863847862u, 915214929u, 969636441u, 1027294024u, 1088380105u,
    1153098554u, 1221665363u, 1294309365u, 1371273005u, 1452813141u, 1539201906u};
static uint32_t note_inc(uint32_t note) { return INC_C9[note % 12u] >> (10u - note / 12u); }
static uint32_t scale_note(int32_t deg) { return deg_note(deg); }
#define NV 6u
static struct {
    volatile uint32_t tinc;
    volatile int32_t gate;
    int32_t amp, lp, lp_prev, prev_raw;
    uint32_t ph, dph, inc, age;
    uint8_t note, slew;
} voice[NV];
static uint32_t ages;
static void play_ex(uint32_t note, uint32_t vel, uint32_t glide_inc, uint32_t slew)
{
    uint32_t v, pick = 0, best = 0xFFFFFFFFu;
    if (note > 127u || !vel) return;
    for (v = 0; v < NV; v++) {
        uint32_t score = voice[v].note == note && voice[v].gate ? 0u
                       : voice[v].gate ? 0x80000000u + voice[v].age : (uint32_t)voice[v].amp + 1u;
        if (score < best) { best = score; pick = v; }
    }
    voice[pick].note = (uint8_t)note;
    voice[pick].age = ++ages;
    voice[pick].tinc = note_inc(note);
    voice[pick].slew = (uint8_t)(slew ? slew : 10u);
    if (glide_inc) {
        voice[pick].inc = glide_inc;            /* start at previous pitch */
        if (voice[pick].amp < 4000) voice[pick].amp = 4000;
    } else if (voice[pick].amp < 4000) {
        voice[pick].inc = voice[pick].tinc;
        voice[pick].ph = 0; voice[pick].dph = 0;
    }
    voice[pick].gate = (int32_t)(vel * 52u * 16u);
}
static void play(uint32_t note, uint32_t vel) { play_ex(note, vel, 0, 10); }
static void stop(uint32_t note)
{
    uint32_t v;
    for (v = 0; v < NV; v++) if (voice[v].note == note) voice[v].gate = 0;
}
static void all_off(void)
{
    uint32_t v;
    for (v = 0; v < NV; v++) voice[v].gate = 0;
}
static int quiet(void)
{
    uint32_t v;
    for (v = 0; v < NV; v++) if (voice[v].gate || voice[v].amp) return 0;
    return 1;
}
static uint32_t lfsr = 0xACE1u;
static int32_t noise(void)
{
    lfsr = (lfsr >> 1) ^ ((lfsr & 1u) ? 0xB400u : 0u);
    return (int32_t)(lfsr & 0x7FFFu) - 16384;
}
static struct { uint32_t wait, left; int32_t amp; uint32_t ph, inc; } kick, hat, click, bass_v, arp_v;
static volatile uint32_t seq_step, press_flash_until;
static volatile uint32_t grid_accent_step;
static volatile int32_t sounding_node = -1;
static volatile uint32_t sounding_until;
static uint32_t bar_no;
static struct { uint32_t due; uint8_t st, note, vel; } mq_out[96];
static volatile uint32_t mq_out_w, mq_out_r;
static void queue_midi(uint32_t st, uint32_t note, uint32_t vel, uint32_t delay_ms)
{
    uint32_t w = mq_out_w;
    if (w - mq_out_r >= 96u) return;
    mq_out[w % 96u].due = fm1_ms + delay_ms;
    mq_out[w % 96u].st = (uint8_t)st;
    mq_out[w % 96u].note = (uint8_t)(note & 127u);
    mq_out[w % 96u].vel = (uint8_t)(vel & 127u);
    mq_out_w = w + 1u;
}
static void queue_note(uint32_t ch, uint32_t note, uint32_t vel, uint32_t len_ms)
{
    queue_midi(0x90u | ch, note, vel, 0);
    queue_midi(0x80u | ch, note, 0, len_ms);
}
static void queue_note_at(uint32_t ch, uint32_t note, uint32_t vel,
                          uint32_t delay_ms, uint32_t len_ms)
{
    queue_midi(0x90u | ch, note, vel, delay_ms);
    queue_midi(0x80u | ch, note, 0, delay_ms + len_ms);
}
static void midi_queue_drain(void)
{   /* scan all: a future note-off must not block due note-ons (bubbles) */
    uint32_t r = mq_out_r, w = mq_out_w, keep = r, i;
    for (i = r; i != w; i++) {
        if ((int32_t)(fm1_ms - mq_out[i % 96u].due) >= 0) {
            midi_send(mq_out[i % 96u].st, mq_out[i % 96u].note,
                      mq_out[i % 96u].vel);
        } else {
            if (keep != i) mq_out[keep % 96u] = mq_out[i % 96u];
            keep++;
        }
    }
    mq_out_r = r;
    mq_out_w = keep;
}
/* scheduled melody notes (sample-timed; vel 0 = stop) */
static struct {
    uint32_t wait, glide_inc;
    uint8_t note, vel, slew, used;
} pend[16];
static void pend_add(uint32_t wait, uint32_t note, uint32_t vel,
                     uint32_t glide_inc, uint32_t slew)
{
    uint32_t i;
    for (i = 0; i < 16u; i++)
        if (!pend[i].used) {
            pend[i].used = 1;
            pend[i].wait = wait;
            pend[i].note = (uint8_t)note;
            pend[i].vel = (uint8_t)vel;
            pend[i].glide_inc = glide_inc;
            pend[i].slew = (uint8_t)slew;
            return;
        }
}

/* ---- bubble twinkle voices (synth side; SPLIT keeps them right) ---- */
#define NBV 12u
static struct {
    uint32_t wait, left, total, ph, inc, inc2, inc3, age;
    int32_t amp;
    uint8_t family, shift, h2, h3;
} bub_voice[NBV];
static uint32_t bub_ages, bub_press_count;
static void bubble_voice_start(uint32_t note, uint32_t family, uint32_t radius,
                               uint32_t seed, uint32_t delay_ms, uint32_t duck)
{
    uint32_t v, pick = 0, best = 0xFFFFFFFFu, vel;
    int32_t amp;
    if (!par_bub_mix || note > 110u) return;
    for (v = 0; v < NBV; v++) {         /* steal quietest / oldest */
        uint32_t score = bub_voice[v].left ?
            (uint32_t)(bub_voice[v].amp > 0 ? bub_voice[v].amp : 0) +
            (bub_ages - bub_voice[v].age) : 0u;
        if (score < best) { best = score; pick = v; }
    }
    vel = radius <= 4u ? 104u : radius >= 9u ? 56u : 82u;
    vel = vel * par_bub_mix / 100u;
    if (!vel) return;
    amp = (int32_t)(vel * 82u) / (int32_t)(duck ? duck : 1u);
    bub_voice[pick].wait = delay_ms * 44u;
    bub_voice[pick].left = 7000u + radius * 3800u;   /* big rings longer */
    bub_voice[pick].total = bub_voice[pick].left;
    bub_voice[pick].amp = amp;
    bub_voice[pick].ph = 0;
    bub_voice[pick].inc = note_inc(note);
    bub_voice[pick].inc2 = bub_voice[pick].inc * 2u;
    bub_voice[pick].inc3 = family == WF_LINE ?
        bub_voice[pick].inc * 11u / 4u : bub_voice[pick].inc * 3u;
    bub_voice[pick].family = (uint8_t)family;
    bub_voice[pick].shift = (uint8_t)(radius <= 4u ? 12u :
                                      radius >= 9u ? 14u : 13u);
    bub_voice[pick].h2 = (uint8_t)(10u + seed % 34u);        /* unique recipe */
    bub_voice[pick].h3 = (uint8_t)(6u + (seed >> 8) % 26u);
    bub_voice[pick].age = ++bub_ages;
    queue_note_at(0, note, vel > 127u ? 127u : vel, delay_ms,
                  180u + radius * 70u);
}
static void bubble_pop(uint32_t i, uint32_t delay_ms, uint32_t duck)
{
    bub.pop_until[i] = fm1_ms + delay_ms + 340u;
    bub.popped[i] = 1;
    bubble_voice_start(bubble_note(i), bub.family[i], bubble_radius(i),
                       hash32(bub.seed, i * 2654435761u), delay_ms, duck);
}
/* key press pops bubbles: SEQUENCE / RANDOM SELECT / ALL / NEAREST */
static void bubbles_trigger(uint32_t key)
{
    uint32_t n = bub_active(), i, count = 0, duck;
    uint8_t order[BN];
    if (!n || !par_bub_mix) return;
    bub_press_count++;
    if (bub_mode() == 0u) {                     /* SEQUENCE: line order */
        for (i = 0; i < BN && count < n; i++) order[count++] = (uint8_t)i;
        /* sort by x (bubble index already follows melody then timbre) */
        {
            uint32_t a, b;
            for (a = 1; a < count; a++)
                for (b = a; b > 0u; b--) {
                    int32_t xa, ya, xb, yb;
                    bubble_pos(order[b], &xa, &ya);
                    bubble_pos(order[b - 1u], &xb, &yb);
                    if (xa >= xb) break;
                    { uint8_t t = order[b]; order[b] = order[b - 1u];
                      order[b - 1u] = t; }
                }
        }
        duck = count > 10u ? 2u : 1u;
        for (i = 0; i < count; i++) bubble_pop(order[i], i * 65u, duck);
    } else if (bub_mode() == 1u) {              /* RANDOM SELECT subset */
        uint32_t want = n / 2u + 3u;
        uint32_t guard = 0;
        while (count < want && guard++ < 200u) {
            uint32_t cand = hash32(bub.seed ^ fm1_ms,
                                   bub_press_count * 131u + guard * 17u + key) % BN;
            uint32_t j, dup = 0;
            if (cand >= n && cand >= mel.n) { /* floaters beyond density skip */ }
            for (j = 0; j < count; j++) if (order[j] == cand) dup = 1;
            if (!dup && cand < n) order[count++] = (uint8_t)cand;
        }
        duck = count > 8u ? 2u : 1u;
        for (i = 0; i < count; i++) bubble_pop(order[i], i * 52u, duck);
    } else if (bub_mode() == 2u) {              /* ALL: chord shimmer */
        duck = n > 8u ? 3u : 2u;
        for (i = 0; i < n; i++) bubble_pop(i, i * 7u, duck);
    } else {                                    /* NEAREST to key position */
        int32_t kx = 14 + (int32_t)key * 212 / 26;
        int32_t ky = 20 + (int32_t)letter_family(key) * 22;
        uint32_t want = n < 6u ? n : 6u, a, b;
        for (i = 0; i < n; i++) order[i] = (uint8_t)i;
        for (a = 1; a < n; a++)
            for (b = a; b > 0u; b--) {
                int32_t xa, ya, xb, yb, da, db;
                bubble_pos(order[b], &xa, &ya);
                bubble_pos(order[b - 1u], &xb, &yb);
                da = (xa - kx) * (xa - kx) + (ya - ky) * (ya - ky);
                db = (xb - kx) * (xb - kx) + (yb - ky) * (yb - ky);
                if (da >= db) break;
                { uint8_t t = order[b]; order[b] = order[b - 1u];
                  order[b - 1u] = t; }
            }
        for (i = 0; i < want; i++) bubble_pop(order[i], i * 58u, 1u);
    }
    press_flash_until = fm1_ms + 220u;
}
static void bubbles_poll(void)                  /* respawn after pop */
{
    uint32_t i;
    for (i = 0; i < BN; i++)
        if (bub.popped[i] && fm1_ms > bub.pop_until[i] + 260u) {
            uint32_t h = hash32(bub.seed, i * 97u + fm1_ms / 1000u);
            bub.popped[i] = 0;
            bub.ox[i] = (int8_t)clampi(bub.ox[i] + (int32_t)(h % 9u) - 4, -10, 10);
            bub.oy[i] = (int8_t)clampi(bub.oy[i] + (int32_t)((h >> 8) % 9u) - 4, -10, 10);
            if (i >= (uint32_t)mel.n + pat.n) {
                bub.x[i] = (uint8_t)clampi(bub.x[i] + (int32_t)((h >> 16) % 11u) - 5, 10, 230);
                bub.y[i] = (uint8_t)clampi(bub.y[i] + (int32_t)((h >> 24) % 11u) - 5, 10, 118);
            }
        }
}
static uint32_t node_dur_steps(uint32_t i)
{
    uint32_t j = i, dur = 0, guard = 0;
    do {
        uint32_t nxt = (j + 1u) % mel.n;
        int32_t d = (int32_t)mel.step[nxt] - (int32_t)mel.step[j];
        if (d <= 0) d += 16;
        dur += (uint32_t)d;
        j = nxt;
    } while (mel.type[j] == NT_TIE && ++guard < NN && dur < 16u);
    return dur < 1u ? 1u : dur > 8u ? 8u : dur;
}
/* the line plays itself: one 16th step of the melody + groove */
static void app_tick(uint32_t tick, uint32_t ofs)
{
    uint32_t step, i;
    uint32_t bpm, step_ms, step_samp;
    if (tick % 6u) return;
    step = tick / 6u;
    seq_step = step;
    if ((step & 15u) == 0u) bar_no++;
    step &= 15u;
    bpm = set.tempo >= 50u && set.tempo <= 180u ? set.tempo : 112u;
    step_ms = 15000u / bpm;
    step_samp = 44100u * 15u / bpm;
    {   /* 0.3 4x4 GRID: cols = beats, rows = lanes, level = density */
        uint32_t col = step >> 2, sub = step & 3u, row;
        grid_accent_step = 0;
        for (row = 0; row < 4u; row++) {
            uint32_t lvl = set.grid[row * 4u + col];
            int trig;
            if (!lvl || (set.grid_mute >> row & 1u)) continue;
            trig = lvl == 1u ? sub == 0u : lvl == 2u ? (sub & 1u) == 0u : 1;
            if (!trig) continue;
            if (row == 0u) {                    /* ACCENT lane */
                grid_accent_step = 1;
                click.wait = ofs; click.left = 2600;
                click.amp = 7000 + (int32_t)lvl * 1800;
                click.ph = 0; click.inc = note_inc(88);
                queue_note(9, 45, 70 + lvl * 14u, 90);
            } else if (row == 1u) {             /* HARMONY lane */
                uint32_t hn = deg_note(4 + (col == 3u ? 2 : 0));
                arp_v.wait = ofs; arp_v.left = 7000;
                arp_v.amp = 1200 + (int32_t)lvl * 700;
                arp_v.ph = 0; arp_v.inc = note_inc(hn);
                queue_note(0, hn, 52 + lvl * 12u, 200);
            } else if (row == 2u) {             /* BASS lane */
                uint32_t bn = deg_note(col == 2u ? 3 : col == 3u ? 4 : 0) - 12u;
                bass_v.wait = ofs; bass_v.left = 10000;
                bass_v.amp = 3000 + (int32_t)lvl * 900;
                bass_v.ph = 0; bass_v.inc = note_inc(bn);
                queue_note(1, bn, 70 + lvl * 12u, 220);
            } else if (par_drums) {             /* DRUM lane */
                if (sub == 0u) {
                    kick.wait = ofs; kick.left = 9000; kick.amp = 15000;
                    kick.ph = 0; kick.inc = note_inc(41);
                    queue_note(9, 36, 100 + lvl * 8u, 140);
                } else {
                    hat.wait = ofs; hat.left = sub == 3u ? 4200u : 1600u;
                    hat.amp = 2600 + (int32_t)lvl * 700;
                    queue_note(9, 42, 60 + lvl * 10u, 70);
                }
            }
        }
    }
    if (par_drums) {
        uint32_t at = ofs + ((step & 1u) ? par_swing * 16u : 0u);
        if (step == 0u || step == 8u ||
            ((mel.accent_mask >> step & 1u) && (step & 3u) == 0u)) {
            kick.wait = ofs; kick.left = 9000; kick.amp = 16500;
            kick.ph = 0; kick.inc = note_inc(41);
            queue_note(9, 36, 110, 140);
            bass_v.wait = ofs; bass_v.left = 10000; bass_v.amp = 4000;
            bass_v.ph = 0; bass_v.inc = note_inc(deg_note(0) - 12u);
            queue_note(1, deg_note(0) - 12u, 88, 220);
        }
        if (mel.accent_mask >> step & 1u) {
            click.wait = at; click.left = 2600; click.amp = 9500;
            click.ph = 0; click.inc = note_inc(84u + pat.zig * 2u);
            queue_note(9, 45, 86, 90);
        }
        if ((step & 1u) && pat.zig >= 2u) {
            hat.wait = at; hat.left = (step & 3u) == 3u ? 4200u : 1600u;
            hat.amp = 3400 + pat.noise_amt * 26;
            queue_note(9, 42, 70, 70);
        }
    }
    for (i = 0; i < mel.n; i++) {
        uint32_t h, note, vel, dur, wait_samp, wait_ms, glide_inc = 0, slew = 10;
        if (mel.step[i] != step) continue;
        if (mel.type[i] == NT_REST || mel.type[i] == NT_TIE) continue;
        h = hash32(bar_no * 131u + mel.seed, i * 17u + step);
        if ((h % 100u) >= par_prob && mel.type[i] != NT_ACCENT) continue;
        note = deg_note(mel.deg[i]);
        if (par_octjump && ((h >> 8) % 100u) < par_octjump)
            note = note + 12u <= 96u ? note + 12u : note - 12u;
        vel = mel.type[i] == NT_ACCENT || grid_accent_step ? 124u :
              (mel.accent_mask >> step & 1u) ? 112u : 96u;
        dur = node_dur_steps(i);
        wait_ms = ((step & 1u) ? par_swing / 4u : 0u) +
                  (par_humanize ? ((h >> 16) % (par_humanize / 2u + 1u)) : 0u);
        wait_samp = ofs + wait_ms * 44u;
        if (mel.type[i] == NT_GLIDE && i > 0u) {
            int32_t dy = mel.y[i] - mel.y[i - 1u];
            int32_t ady = dy < 0 ? -dy : dy;
            glide_inc = note_inc(deg_note(mel.deg[i - 1u]));
            slew = 10u + (uint32_t)clampi(ady / 12, 0, 5);
        }
        pend_add(wait_samp, note, vel, glide_inc, slew);
        pend_add(wait_samp + dur * step_samp * 9u / 10u, note, 0, 0, 10);
        queue_note_at(0, note, vel, wait_ms, dur * step_ms * 9u / 10u);
        sounding_node = (int32_t)i;
        sounding_until = fm1_ms + dur * step_ms;
        if (mel.type[i] == NT_LOOP && dur >= 2u) {   /* retrigger halfway */
            pend_add(wait_samp + dur * step_samp / 2u, note, vel - 14u, 0, 10);
            queue_note_at(0, note, vel - 14u, wait_ms + dur * step_ms / 2u,
                          dur * step_ms / 3u);
        }
        if (mel.branch[i] && par_arpamt > 5u) {      /* branch = harmony */
            uint32_t hn = deg_note(mel.deg[i] + mel.branch[i]);
            arp_v.wait = wait_samp;
            arp_v.left = 7000;
            arp_v.amp = 1600 + (int32_t)par_arpamt * 34;
            arp_v.ph = 0;
            arp_v.inc = note_inc(hn);
            queue_note_at(0, hn, 64, wait_ms, dur * step_ms * 9u / 10u);
        }
    }
}
#define CLOCK_TICK(tick, ofs) app_tick(tick, ofs)
#include "kit_clock.h"

static void pattern_key_press(uint32_t key);
static volatile uint32_t panel_note;
static void midi_note_hook(uint32_t on, uint32_t note, uint32_t vel)
{
    if (on && !panel_note) pattern_key_press(note % 27u);
    if (on) play(note, vel); else stop(note);
}
#define MIDI_NOTE(on, note, vel) midi_note_hook(on, note, vel)
#define MIDI_PANIC() all_off()
static volatile uint8_t midi_q[128][3];
static volatile uint32_t midi_qw, midi_qr;
static void midi_queue(uint32_t type, uint32_t a, uint32_t b)
{
    if (midi_qw - midi_qr >= 128u) return;
    midi_q[midi_qw % 128u][0] = (uint8_t)type;
    midi_q[midi_qw % 128u][1] = (uint8_t)a;
    midi_q[midi_qw % 128u][2] = (uint8_t)b;
    midi_qw++;
}
#define MIDI_CC(n, v) midi_queue(0u, (n), (v))
#define MIDI_PROGRAM(n) midi_queue(1u, (n), 0u)
static uint32_t midi_last_ms, midi_seq, midi_dirty_flag;
#include "kit_midi.h"

/* ---- audio ---- */
#define ECHO_LEN 16384u
static int16_t echo_buf[ECHO_LEN];
static uint32_t echo_pos;
static int16_t scope_buf[240];          /* live output trace (decimated) */
static volatile uint32_t scope_pos;
static int32_t soft_clip(int32_t x)
{
    if (x > 24000) x = 24000 + (x - 24000) / 4;
    else if (x < -24000) x = -24000 + (x + 24000) / 4;
    return x > 32767 ? 32767 : x < -32767 ? -32767 : x;
}
static int32_t table_sample(uint32_t ph, int32_t amp)
{
    uint32_t idx = ph >> 25, frac = (ph >> 17) & 255u;
    int32_t a = pat.table[idx], b = pat.table[(idx + 1u) & 127u];
    int32_t v = a + (b - a) * (int32_t)frac / 256;
    return v * amp / 24000;
}
static int32_t wave_morph_sample(uint32_t ph, int32_t a4, int32_t wave_eff)
{   /* WAVE MORPH: sine->tri->saw->square(PWM)->drawn line table */
    int32_t x = (int32_t)(ph >> 16);            /* 0..65535 */
    int32_t sn = (sine(ph) * a4) >> 15;
    int32_t tr = ((x < 32768 ? -32768 + 2 * x : 98304 - 2 * x) * a4) >> 15;
    int32_t sw = ((x - 32768) * a4) >> 15;
    int32_t duty = (10 + (int32_t)par_pwm * 40 / 100) * 655;
    int32_t sq = x < duty ? a4 * 3 / 4 : -a4 * 3 / 4;
    int32_t tab = table_sample(ph, a4);
    int32_t seg = wave_eff / 25, fr = wave_eff % 25;
    int32_t wa = seg == 0 ? sn : seg == 1 ? tr : seg == 2 ? sw : sq;
    int32_t wb = seg == 0 ? tr : seg == 1 ? sw : seg == 2 ? sq : tab;
    return seg >= 4 ? tab : wa + (wb - wa) * fr / 25;
}
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t v, i;
    int32_t vol;
    static int32_t send[256];
    static int32_t drum_l[256], drum_r[256], synth_l[256], synth_r[256];
    int32_t cutoff = clampi((int32_t)pat.cutoff + (int32_t)par_filter - 50 +
                            ((int32_t)par_bright - 50) / 2 + pat.zig * 3 +
                            par_drift[0] / 2, 4, 100);
    int32_t fk = 10 + cutoff * 230 / 100;
    int32_t reso = pat.reso * 110 / 100;
    int32_t wave_eff = clampi((int32_t)par_waveblend + par_drift[1], 0, 100);
    int32_t noise_mix = clampi((int32_t)pat.noise_amt * (int32_t)par_noise / 100 +
                               par_drift[3] / 2, 0, 120);
    uint32_t rel = pat.decay_sh + (100u - par_decay) / 18u;
    if (rel < 4u) rel = 4u;
    if (rel > 14u) rel = 14u;
    clock_audio(n);
    for (i = 0; i < 16u; i++) {        /* fire scheduled melody notes */
        if (!pend[i].used) continue;
        if (pend[i].wait <= n) {
            if (pend[i].vel)
                play_ex(pend[i].note, pend[i].vel, pend[i].glide_inc, pend[i].slew);
            else
                stop(pend[i].note);
            pend[i].used = 0;
        } else pend[i].wait -= n;
    }
    vol = midi_vol_q15();
    for (i = 0; i < n; i++) { send[i] = 0; drum_l[i] = drum_r[i] = synth_l[i] = synth_r[i] = 0; }
    for (v = 0; v < NV; v++) {
        uint32_t ph = voice[v].ph, dph = voice[v].dph, inc = voice[v].inc;
        int32_t amp = voice[v].amp, g = voice[v].gate, lp = voice[v].lp, lpp = voice[v].lp_prev;
        if (!amp && !g && !lp) continue;
        for (i = 0; i < n; i++) {
            int32_t s, a4;
            if (amp < g) { amp += (int32_t)pat.attack * 14; if (amp > g) amp = g; }
            else if (amp > g) { amp -= (amp >> rel) + 1; if (amp < g) amp = g; }
            inc += (uint32_t)(((int32_t)(voice[v].tinc - inc)) >> voice[v].slew);
            ph += inc;
            dph += inc + (uint32_t)((int32_t)(inc >> 8) * (int32_t)pat.detune / 900);
            a4 = amp >> 4;
            s = wave_morph_sample(ph, a4, wave_eff);
            if (pat.detune > 8u)
                s += wave_morph_sample(dph, a4 * (int32_t)pat.detune / 170,
                                       wave_eff);
            if (par_fold) {                     /* wavefold shaping */
                int32_t thr = a4 * (100 - (int32_t)par_fold / 2) / 100 + 1;
                if (s > thr) s = 2 * thr - s;
                else if (s < -thr) s = -2 * thr - s;
                if (s > thr) s = 2 * thr - s;
                else if (s < -thr) s = -2 * thr - s;
            }
            if (par_tilt != 50u) {              /* harmonic tilt */
                int32_t d = s - voice[v].prev_raw;
                s += d * ((int32_t)par_tilt - 50) / 60;
            }
            voice[v].prev_raw = s;
            if (noise_mix) s += (noise() * a4 / 16384) * noise_mix / 260;
            {
                int32_t pre = s;
                lp += ((s - lp + ((s - lpp) * reso >> 8)) * fk) >> 8;
                lpp = pre;
                if (lp > 30000) lp = 30000;
                if (lp < -30000) lp = -30000;
                s = lp;
            }
            s = (s * vol) >> 15;
            synth_l[i] += s;
            synth_r[i] += s;
            send[i] += s;
        }
        voice[v].ph = ph; voice[v].dph = dph; voice[v].inc = inc;
        voice[v].amp = amp; voice[v].lp = lp; voice[v].lp_prev = lpp;
    }
    for (v = 0; v < NBV; v++) {         /* bubble twinkles: synth side */
        if (!bub_voice[v].left) continue;
        for (i = 0; i < n; i++) {
            int32_t s, a = bub_voice[v].total ?
                bub_voice[v].amp * (int32_t)bub_voice[v].left /
                (int32_t)bub_voice[v].total : 0;
            if (bub_voice[v].wait) { bub_voice[v].wait--; continue; }
            if (!bub_voice[v].left) break;
            bub_voice[v].left--;
            bub_voice[v].ph += bub_voice[v].inc;
            {
                uint32_t ph = bub_voice[v].ph;
                int32_t x = (int32_t)(ph >> 16);
                int32_t sn = sine(ph);
                int32_t h2 = sine(ph * 2u) * bub_voice[v].h2 / 100;
                int32_t h3 = sine(ph * 3u) * bub_voice[v].h3 / 100;
                switch (bub_voice[v].family) {
                case WF_TRI: s = sn - sine(ph * 3u) / 9 + h2 / 2; break;
                case WF_SAW: s = (x - 32768) * 3 / 5 + h2 + h3; break;
                case WF_SQUARE: s = (x < 32768 ? 18000 : -18000) + h3; break;
                case WF_LINE:   /* gold shimmer: inharmonic partial */
                    s = sn + sine(ph * 11u / 4u) * 2 / 5 + h2 / 2; break;
                default: s = sn + h2 / 3; break;    /* sine pure bell */
                }
            }
            s = (s * a) >> 15;
            s = (s * vol) >> 15;
            synth_l[i] += s;
            synth_r[i] += s;
            send[i] += s;
        }
    }
    for (i = 0; i < n; i++) {
        int32_t ds = 0, ss = 0;
        if (kick.left) {
            if (kick.wait) kick.wait--;
            else {
                kick.ph += kick.inc;
                kick.inc -= kick.inc >> 9;
                ds += (sine(kick.ph) * kick.amp) >> 15;
                kick.amp -= kick.amp >> 8;
                kick.left--;
            }
        }
        if (click.left) {
            if (click.wait) click.wait--;
            else {
                click.ph += click.inc;
                ds += ((sine(click.ph) * click.amp) >> 15) + (noise() * click.amp >> 17);
                click.amp -= click.amp >> 6;
                click.left--;
            }
        }
        if (hat.left) {
            if (hat.wait) hat.wait--;
            else {
                ds += (noise() * hat.amp) >> 15;
                hat.amp -= hat.amp >> 6;
                hat.left--;
            }
        }
        if (bass_v.left) {
            if (bass_v.wait) bass_v.wait--;
            else {
                bass_v.ph += bass_v.inc;
                ss += table_sample(bass_v.ph, bass_v.amp * 2 / 3);
                bass_v.amp -= bass_v.amp >> 10;
                bass_v.left--;
            }
        }
        if (arp_v.left) {
            if (arp_v.wait) arp_v.wait--;
            else {
                arp_v.ph += arp_v.inc;
                int32_t as = table_sample(arp_v.ph, arp_v.amp);
                ss += as;
                send[i] += (as * vol) >> 15;
                arp_v.amp -= arp_v.amp >> 6;
                arp_v.left--;
            }
        }
        if (ds) {
            int32_t d = (ds * vol) >> 15;
            drum_l[i] += d;
            drum_r[i] += d * 3 / 4;
        }
        if (ss) {
            int32_t s2 = (ss * vol) >> 15;
            synth_l[i] += s2;
            synth_r[i] += s2;
        }
    }
    {
        uint32_t bpm = clk_tempo >= 40u && clk_tempo <= 240u ? clk_tempo : 112u;
        uint32_t delay = 44100u * 45u / bpm;
        int32_t echo_amt = clampi((int32_t)par_echo * pat.echo_mul / 100 +
                                  par_drift[2], 0, 110);
        int32_t fb = echo_amt * 105 / 100, wet = echo_amt * 180 / 100;
        if (delay >= ECHO_LEN) delay = ECHO_LEN - 1u;
        for (i = 0; i < n; i++) {
            uint32_t rp = (echo_pos + ECHO_LEN - delay) & (ECHO_LEN - 1u);
            int32_t d = echo_buf[rp];
            int32_t w = send[i] + ((d * fb) >> 8);
            if (w > 30000) w = 30000;
            if (w < -30000) w = -30000;
            echo_buf[echo_pos] = (int16_t)w;
            echo_pos = (echo_pos + 1u) & (ECHO_LEN - 1u);
            if (wet && d) {
                int32_t e = (d * wet) >> 8;
                synth_l[i] += e;
                synth_r[i] += e * 3 / 4;
            }
        }
    }
    for (i = 0; i < n; i++) {
        int32_t l, r;
        switch (par_outmode) {
        case 1: l = (drum_l[i] + drum_r[i]) * 2 / 3;
                r = (synth_l[i] + synth_r[i]) * 2 / 3; break;
        case 2: l = drum_l[i]; r = drum_r[i]; break;
        case 3: l = synth_l[i]; r = synth_r[i]; break;
        default: l = drum_l[i] + synth_l[i]; r = drum_r[i] + synth_r[i]; break;
        }
        out[2u * i] = soft_clip(l);
        out[2u * i + 1u] = soft_clip(r);
        if ((i & 1u) == 0u) {           /* oscilloscope feed: synth side */
            scope_buf[scope_pos] = (int16_t)clampi(synth_r[i], -32767, 32767);
            scope_pos = (scope_pos + 1u) % 240u;
        }
    }
}

#include "kit_mirror.h"
#define BACKUP_TAG0 'B'
#define BACKUP_TAG1 'L'
#define BACKUP_STOP() (all_off(), clock_stop())
#include "kit_backup.h"

/* ---- banner, actions, presets, growth, editing ---- */
static char banner[28];
static uint32_t banner_until, banner_seq;
static void set_banner(const char *s)
{
    uint32_t i = 0;
    while (s[i] && i < 27u) { banner[i] = s[i]; i++; }
    banner[i] = 0;
    banner_until = fm1_ms + 1500u;
    banner_seq++;
}
static char *put(char *p, const char *a) { while (*a) *p++ = *a++; *p = 0; return p; }
static char *put_u(char *p, uint32_t v)
{
    char b[10];
    uint32_t n = 0;
    do { b[n++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (n) *p++ = b[--n];
    *p = 0;
    return p;
}
static char *put_i(char *p, int32_t v)
{
    if (v < 0) { *p++ = '-'; v = -v; } else *p++ = '+';
    return put_u(p, (uint32_t)v);
}
static void banner_line(const char *tag)
{
    char s[28], *p = s;
    p = put(p, tag);
    p = put(p, "LINE-");
    if (mel.id < 1000u) *p++ = '0';
    if (mel.id < 100u) *p++ = '0';
    if (mel.id < 10u) *p++ = '0';
    put_u(p, mel.id);
    set_banner(s);
}
static const char *const MODE_NAME[4] = {"FREE", "LOCK", "MUTATE", "KEY"};
static const char *const OUT_NAME[4] = {"OUT: MIX", "OUT: SPLIT L=DRUM R=SYN",
                                        "OUT: DRUMS ONLY", "OUT: SYNTH ONLY"};
static uint32_t lb_rng = 0x2545F491u, press_count;
static uint32_t rnd(uint32_t n)
{
    lb_rng ^= lb_rng << 13;
    lb_rng ^= lb_rng >> 17;
    lb_rng ^= lb_rng << 5;
    lb_rng += fm1_ms + press_count * 2654435761u;
    return n ? lb_rng % n : 0;
}
static uint32_t edit_on, grow_on;
static void pattern_adopt(void);
/* 0.3: a typed letter becomes a complex pattern sound. Family sets the
 * morph centre; glyph strokes shape PWM/fold/tilt/filter/decay; an arp
 * figure from the glyph rows rings after the key note. */
static void apply_voice_letter(uint32_t key, int arp_figure)
{
    uint32_t li = key < 26u ? (uint32_t)(QWERTY_KEYS[key] - 'A') : 26u;
    uint32_t fam = letter_family(key);
    uint32_t pixels = 0, rows_hit = 0, r, c;
    int32_t var;
    for (r = 0; r < 7u; r++) {
        if (GLYPH[li][r]) rows_hit++;
        for (c = 0; c < 5u; c++) if (GLYPH[li][r] >> (4u - c) & 1u) pixels++;
    }
    var = (int32_t)((li * 7u) % 13u) - 6;       /* per-letter morph offset */
    set.voice_letter = (uint8_t)key;
    set.voice_family = (uint8_t)fam;
    set.waveblend = (uint8_t)clampi(
        fam == WF_LINE ? 100 : (int32_t)fam * 25 + var, 0, 100);
    set.pwm = (uint8_t)clampi(18 + (int32_t)pixels * 3, 10, 95);
    /* fold/tilt scaled by family so sine stays pure, saw/square get grit */
    set.fold = (uint8_t)clampi(((int32_t)rows_hit * 9 - 18) *
        (fam == WF_SINE ? 1 : fam == WF_TRI ? 2 : 4) / 4, 0, 70);
    set.tilt = (uint8_t)clampi(32 + (int32_t)pixels * 2 -
        (fam == WF_SINE ? 14 : 0), 15, 90);
    set.filter = (uint8_t)clampi(38 + (int32_t)rows_hit * 8, 20, 95);
    set.decay = (uint8_t)clampi(30 + (int32_t)pixels * 3, 20, 95);
    par_sync();
    if (arp_figure && !grid_on) {
        uint32_t base_deg = key * SCALE_LEN[set.scale] / 7u;
        uint32_t n1 = deg_note((int32_t)base_deg + 2);
        uint32_t n2 = deg_note((int32_t)base_deg + 4);
        pend_add(5292, n1, 68, 0, 10);
        pend_add(5292 + 4200, n1, 0, 0, 10);
        pend_add(10584, n2, 58, 0, 10);
        pend_add(10584 + 4200, n2, 0, 0, 10);
        queue_note_at(0, n1, 68, 120, 95);
        queue_note_at(0, n2, 58, 240, 95);
    }
}
static void voice_banner(const char *tag, uint32_t slot1)
{
    char s[28], *p = s;
    p = put(p, tag);
    *p++ = set.voice_letter < 26u ? QWERTY_KEYS[set.voice_letter] : '*';
    *p++ = '-';
    p = put(p, WAVE_NAME[set.voice_family]);
    if (slot1) { *p++ = '-'; p = put_u(p, slot1); }
    *p = 0;
    set_banner(s);
}
static void save_library(void)
{
    uint32_t s = set.lib_cur, i;
    lines_to_set();
    set.lib[s].valid = 1;
    set.lib[s].letter = set.voice_letter;
    set.lib[s].family = set.voice_family;
    set.lib[s].morph = set.waveblend;
    set.lib[s].pwm = set.pwm; set.lib[s].fold = set.fold;
    set.lib[s].tilt = set.tilt; set.lib[s].filter = set.filter;
    set.lib[s].decay = set.decay; set.lib[s].noise = set.noise;
    set.lib[s].tim_n = pat.n; set.lib[s].seed = pat.seed;
    for (i = 0; i < pat.n; i++) {
        set.lib[s].tim_x[i] = (uint8_t)pat.x[i];
        set.lib[s].tim_y[i] = (uint8_t)pat.y[i];
    }
    set.lib_cur = (uint8_t)((s + 1u) & 7u);
    settings_save(&set, sizeof set);
    voice_banner("SAVED ", s + 1u);
}
static void recall_library_at(uint32_t s)
{
    uint32_t i;
    if (!set.lib[s].valid) { set_banner("NO SAVED SOUNDS YET"); return; }
    set.voice_letter = set.lib[s].letter;
    set.curkey = set.lib[s].letter;
    set.voice_family = set.lib[s].family;
    set.waveblend = set.lib[s].morph;
    set.pwm = set.lib[s].pwm; set.fold = set.lib[s].fold;
    set.tilt = set.lib[s].tilt; set.filter = set.lib[s].filter;
    set.decay = set.lib[s].decay; set.noise = set.lib[s].noise;
    pat.n = set.lib[s].tim_n >= 3u && set.lib[s].tim_n <= TN ?
            set.lib[s].tim_n : 8u;
    pat.seed = set.lib[s].seed;
    for (i = 0; i < pat.n; i++) {
        pat.x[i] = clampi(set.lib[s].tim_x[i], 10, 230);
        pat.y[i] = clampi(set.lib[s].tim_y[i], 8, 136);
    }
    pat.nchord = 0; pat.loop_mask = 0;
    tim_derive(); mel_derive(); par_sync(); pattern_adopt();
    voice_banner("USE ", s + 1u);
}
static uint32_t lib_cursor;
static void recall_library(void)
{
    uint32_t i;
    for (i = 0; i < 8u; i++) {
        uint32_t s = (lib_cursor + i) & 7u;
        if (set.lib[s].valid) { lib_cursor = s + 1u; recall_library_at(s); return; }
    }
    set_banner("NO SAVED SOUNDS YET");
}
static void grid_randomize(void)
{
    uint32_t i;
    press_count++;
    for (i = 0; i < 16u; i++) {
        uint32_t r = rnd(100u);
        set.grid[i] = (uint8_t)(r < 34u ? 0 : r < 62u ? 1 : r < 86u ? 2 : 3);
    }
    if (!set.grid[12]) set.grid[12] = 2;        /* keep a drum anchor */
    set_banner("GRID RANDOM!");
}
static void grid_clear(void)
{
    uint32_t i;
    for (i = 0; i < 16u; i++) set.grid[i] = 0;
    set_banner("GRID CLEAR");
}
static void save_grid_slot(void)
{
    uint32_t s = set.grid_cur, i;
    for (i = 0; i < 16u; i++) set.grid_slot[s][i] = set.grid[i];
    set.grid_slot_valid[s] = 1;
    set.grid_cur = (uint8_t)((s + 1u) & 7u);
    settings_save(&set, sizeof set);
    {
        char b[28], *p = b;
        p = put(p, "GRID SAVED ");
        put_u(p, s + 1u);
        set_banner(b);
    }
}
static uint32_t grid_cursor_slot;
static void recall_grid_slot(void)
{
    uint32_t i, j;
    for (i = 0; i < 8u; i++) {
        uint32_t s = (grid_cursor_slot + i) & 7u;
        if (set.grid_slot_valid[s]) {
            grid_cursor_slot = s + 1u;
            for (j = 0; j < 16u; j++) set.grid[j] = set.grid_slot[s][j];
            char b[28], *p = b;
            p = put(p, "GRID SLOT ");
            put_u(p, s + 1u);
            set_banner(b);
            return;
        }
    }
    set_banner("NO SAVED GRIDS YET");
}
static void pattern_adopt(void)
{
    lines_to_set();
    press_flash_until = fm1_ms + 220u;
}

/* ---- 0.4 WORD MODE: typed letters spell a savable word ---- */
static uint32_t word_on, word_playing, word_idx, word_next_ms, word_note_cur;
static const char *const WORD_PRESETS[8] =
    {"HELLO", "MUSIC", "TOKYO", "JIMMY", "BLENDER", "BUBBLE", "LINEBOX", "SUSHI"};
static uint32_t key_for_letter(char c)
{
    uint32_t k;
    for (k = 0; k < 26u; k++) if (QWERTY_KEYS[k] == c) return k;
    return 10u;
}
static void word_to_str(char *out)
{
    uint32_t i;
    for (i = 0; i < set.word_len && i < WORD_MAX; i++)
        out[i] = QWERTY_KEYS[set.word[i] % 26u];
    out[i] = 0;
}
static void word_banner(const char *tag)
{
    char s[28], w[WORD_MAX + 1], *p = s;
    word_to_str(w);
    p = put(p, tag);
    put(p, w[0] ? w : "(EMPTY)");
    set_banner(s);
}
static uint32_t word_letter_note(uint32_t key)
{   /* pitch contour from the alphabet: A low .. Z high, scale-quantized */
    uint32_t alpha = key < 26u ? (uint32_t)(QWERTY_KEYS[key] - 'A') : 13u;
    return deg_note((int32_t)(alpha * 12u / 25u));
}
static void word_spawn_twinkles(uint32_t key, uint32_t idx)
{
    uint32_t fam = letter_family(key), j, popped = 0;
    uint32_t base = word_letter_note(key);
    for (j = 0; j < BN && popped < 2u; j++)
        if (bub.family[j] == fam && j < bub_active()) {
            bubble_pop(j, popped * 70u, 1u);
            popped++;
        }
    bubble_voice_start(base + 12u <= 100u ? base + 12u : base, fam,
                       5u + idx % 5u, hash32(set.bub_seed, key * 131u + idx),
                       40u, 1u);
    bubble_voice_start(deg_note((int32_t)(key % 7u) + SCALE_LEN[set.scale]),
                       fam, 4u, hash32(set.bub_seed, key * 977u + idx),
                       130u, 1u);
}
static void word_type_letter(uint32_t key)
{
    if (key >= 26u) {                           /* heart = backspace */
        if (set.word_len) set.word_len--;
        word_banner("WORD: ");
        return;
    }
    if (set.word_len < WORD_MAX) {
        set.word[set.word_len++] = (uint8_t)key;
        word_banner("WORD: ");
    } else set_banner("WORD FULL (12)");
    apply_voice_letter(key, 0);
    word_spawn_twinkles(key, set.word_len);
    lines_to_set();
}
static void word_set_preset(uint32_t idx)
{
    const char *w = WORD_PRESETS[idx & 7u];
    uint32_t i = 0;
    set.word_preset = (uint8_t)(idx & 7u);
    while (w[i] && i < WORD_MAX) { set.word[i] = (uint8_t)key_for_letter(w[i]); i++; }
    set.word_len = (uint8_t)i;
    word_idx = 0;
    word_banner("WORD: ");
    lines_to_set();
}
static void word_save_slot(void)
{
    uint32_t s = set.word_cur, i;
    if (!set.word_len) { set_banner("TYPE A WORD FIRST"); return; }
    set.word_slot[s].valid = 1;
    set.word_slot[s].len = set.word_len;
    for (i = 0; i < WORD_MAX; i++) set.word_slot[s].keys[i] = set.word[i];
    set.word_cur = (uint8_t)((s + 1u) & 7u);
    lines_to_set();
    settings_save(&set, sizeof set);
    word_banner("SAVED WORD ");
}
static uint32_t word_recall_cursor;
static void word_recall_slot(void)
{
    uint32_t i, j;
    for (i = 0; i < 8u; i++) {
        uint32_t s = (word_recall_cursor + i) & 7u;
        if (set.word_slot[s].valid && set.word_slot[s].len) {
            word_recall_cursor = s + 1u;
            set.word_len = set.word_slot[s].len;
            for (j = 0; j < WORD_MAX; j++) set.word[j] = set.word_slot[s].keys[j];
            word_idx = 0;
            word_banner("WORD: ");
            lines_to_set();
            return;
        }
    }
    set_banner("NO SAVED WORDS YET");
}
static void word_play_toggle(void)
{
    if (word_playing) {
        word_playing = 0;
        if (word_note_cur) stop(word_note_cur);
        word_note_cur = 0;
        set_banner("WORD STOP");
        return;
    }
    if (!set.word_len) { set_banner("TYPE A WORD FIRST"); return; }
    word_playing = 1;
    word_idx = 0;
    word_next_ms = fm1_ms;
    word_banner("PLAY WORD ");
}
static void word_poll(void)
{
    uint32_t key, note, vel, interval;
    if (!word_playing || !set.word_len) return;
    if ((int32_t)(fm1_ms - word_next_ms) < 0) return;
    interval = 30000u / (set.tempo >= 50u && set.tempo <= 180u ? set.tempo : 112u);
    word_next_ms = fm1_ms + interval;
    if (word_idx >= set.word_len) word_idx = 0;
    key = set.word[word_idx];
    apply_voice_letter(key, 0);
    note = word_letter_note(key);
    vel = letter_family(key) == WF_SINE ? 88u : 104u;
    if (word_note_cur && word_note_cur != note) stop(word_note_cur);
    play(note, vel);
    word_note_cur = note;
    pend_add(interval * 40u, note, 0, 0, 10);
    queue_note(0, note, vel, interval * 9u / 10u);
    word_spawn_twinkles(key, word_idx);
    press_flash_until = fm1_ms + 200u;
    word_idx++;
}
static void word_toggle_mode(void)
{
    word_on = !word_on;
    if (word_on) { grid_on = 0; edit_on = 0; word_banner("WORD MODE: "); }
    else {
        if (word_playing) word_play_toggle();
        set_banner("LINE MODE");
    }
}
static void bubbles_randomize(void)
{
    press_count++;
    bubbles_generate(hash32(fm1_ms + press_count * 99991u, lb_rng ^ 0xB0BBu));
    lines_to_set();
    set_banner("BUBBLES RANDOM!");
}
/* the RANDOM SWITCH in action, called on every key / MIDI note press */
static void pattern_key_press(uint32_t key)
{
    press_count++;
    set.curkey = (uint8_t)(key % 27u);
    if (word_on) { word_type_letter(key % 27u); return; }
    switch (set.mode) {
    case 1:   /* LOCK: lines stay, only pitch changes */
        press_flash_until = fm1_ms + 220u;
        break;
    case 2:   /* MUTATE: nudge both lines a little */
        mel_mutate(1 + (int32_t)set.mutstep / 9, press_count * 131u + key);
        tim_mutate(1 + (int32_t)set.mutstep / 12, press_count * 137u + key);
        bubbles_drift(2 + (int32_t)set.mutstep / 12, press_count * 139u + key);
        pattern_adopt();
        break;
    case 3:   /* KEY: each key owns its lines */
        if (!set.key_seed[key % 27u])
            set.key_seed[key % 27u] = hash32(fm1_ms + press_count * 977u, key * 131u + 7u);
        pat_generate(set.key_seed[key % 27u], key % 27u);
        pattern_adopt();
        break;
    default:  /* FREE: brand-new melody + timbre every press */
        pat_generate(hash32(fm1_ms + press_count * 2654435761u, key * 40503u + lb_rng),
                     key % 27u);
        pattern_adopt();
        break;
    }
    apply_voice_letter(key % 27u, 1);   /* typed letter = pattern sound */
    bubbles_trigger(key % 27u);         /* key pops the bubbles */
    lines_to_set();
}
/* curated melodic lines: step, degree, type, branch */
typedef struct { int8_t step, deg, type, branch; } preset_node;
static const preset_node PRESET_LINES[8][12] = {
    {{0,5,3,2},{2,7,0,0},{4,5,0,2},{6,4,4,0},{8,5,3,2},{10,9,0,0},{12,7,0,2},{14,5,5,0},{-1,0,0,0}},
    {{0,0,3,4},{3,2,0,0},{6,4,0,2},{8,5,0,0},{11,4,4,0},{12,2,0,2},{14,0,0,4},{-1,0,0,0}},
    {{0,7,0,0},{1,5,0,0},{2,7,0,2},{4,10,3,0},{6,9,0,0},{8,7,4,2},{10,5,0,0},{12,4,0,2},{14,5,5,0},{-1,0,0,0}},
    {{0,4,0,2},{4,4,1,0},{6,6,0,0},{8,9,3,2},{10,7,4,0},{12,5,0,0},{14,4,0,2},{-1,0,0,0}},
    {{0,2,3,0},{2,2,0,2},{4,5,0,0},{5,7,0,0},{7,5,4,2},{8,4,0,0},{10,2,0,2},{12,0,0,4},{14,2,5,0},{-1,0,0,0}},
    {{0,9,0,2},{2,7,0,0},{4,10,3,0},{6,7,1,0},{8,5,4,2},{10,7,0,0},{12,9,0,2},{14,12,3,0},{-1,0,0,0}},
    {{0,0,3,2},{2,4,0,0},{4,7,0,2},{6,4,0,0},{8,5,3,2},{10,4,4,0},{12,2,0,0},{14,0,5,4},{-1,0,0,0}},
    {{0,5,0,0},{2,5,2,0},{4,7,0,2},{6,10,3,0},{8,9,4,0},{10,7,0,2},{11,5,0,0},{12,4,0,0},{14,5,3,2},{-1,0,0,0}}};
static const struct { uint32_t tim_seed; uint8_t key, scale, density, wild; } PRESETS[8] = {
    {0x0A11CE01u, 12, 0, 40, 30}, {0x0B22CE02u, 4, 0, 55, 45},
    {0x0C33CE03u, 16, 1, 65, 55}, {0x0D44CE04u, 8, 2, 45, 25},
    {0x0E55CE05u, 20, 0, 75, 65}, {0x0F66CE06u, 2, 3, 50, 40},
    {0x1077CE07u, 14, 1, 60, 50}, {0x1188CE08u, 24, 2, 85, 75}};
static void load_preset(uint32_t idx)
{
    uint32_t i;
    set.preset = (uint8_t)(idx & 7u);
    set.density = PRESETS[set.preset].density;
    set.wild = PRESETS[set.preset].wild;
    set.curkey = PRESETS[set.preset].key;
    set.scale = PRESETS[set.preset].scale;
    mel.n = 0;
    mel.seed = hash32(PRESETS[set.preset].tim_seed, 0x9E57u);
    for (i = 0; i < 12u && PRESET_LINES[set.preset][i].step >= 0; i++) {
        mel.x[mel.n] = (int16_t)step_x((uint32_t)PRESET_LINES[set.preset][i].step);
        mel.y[mel.n] = (int16_t)y_from_deg(PRESET_LINES[set.preset][i].deg);
        mel.type[mel.n] = (uint8_t)PRESET_LINES[set.preset][i].type;
        mel.branch[mel.n] = PRESET_LINES[set.preset][i].branch;
        mel.tag[mel.n] = next_tag++;
        mel.n++;
    }
    tim_generate(PRESETS[set.preset].tim_seed, set.curkey);
    bubbles_generate(hash32(PRESETS[set.preset].tim_seed, 0xB0BBu));
    for (i = 0; i < 16u; i++) set.grid[i] = GRID_PRESETS[set.preset][i];
    set.grid_mute = 0;
    apply_voice_letter(set.curkey, 0);
    for (i = 0; i < 4u; i++) set.drift[i] = 0;
    par_sync();
    mel_derive();
    pattern_adopt();
    {
        char s[28], *p = s;
        p = put(p, "PRESET ");
        p = put_u(p, set.preset + 1u);
        p = put(p, " LINE-");
        put_u(p, mel.id);
        set_banner(s);
    }
}
static void randomize_melody(void)
{
    press_count++;
    mel_generate(hash32(fm1_ms + press_count * 31337u, set.curkey * 977u + lb_rng),
                 set.curkey);
    pattern_adopt();
    banner_line("NEW MELODY ");
}
static void randomize_timbre(void)
{
    press_count++;
    tim_generate(hash32(fm1_ms + press_count * 27183u, set.curkey * 613u + lb_rng),
                 set.curkey);
    mel_derive();
    pattern_adopt();
    banner_line("NEW TIMBRE ");
}
static void algorithm_surprise(void)
{
    uint32_t i;
    press_count++;
    set.density = (uint8_t)(25u + rnd(70u));
    set.wild = (uint8_t)(35u + rnd(65u));
    set.curkey = (uint8_t)rnd(27u);
    pat_generate(hash32(fm1_ms + press_count * 99991u, lb_rng ^ 0xA160u), set.curkey);
    for (i = 0; i < 4u; i++) set.drift[i] = (int8_t)((int32_t)rnd(25u) - 12);
    par_sync();
    pattern_adopt();
    banner_line("ALGORITHM! ");
}
static void weird_mutate(void)
{
    press_count++;
    mel_mutate(14 + (int32_t)rnd(16u), press_count * 733u);
    tim_mutate(16 + (int32_t)rnd(18u), press_count * 739u);
    if (rnd(2u) && mel.n > 2u)
        mel.type[1u + rnd(mel.n - 1u)] = (uint8_t)rnd(6u);
    if (rnd(2u)) pat.loop_mask ^= (uint16_t)(1u << rnd(pat.n));
    bubbles_drift(10, press_count * 743u);
    tim_derive();
    mel_derive();
    pattern_adopt();
    banner_line("WEIRD! ");
}
/* ---- ALGORITHM GROW: the line grows, the synth drifts ---- */
static void mel_insert(uint32_t at, int32_t x, int32_t y, uint8_t type, int8_t branch)
{
    uint32_t i;
    if (mel.n >= NN) return;
    if (at > mel.n) at = mel.n;
    for (i = mel.n; i > at; i--) {
        mel.x[i] = mel.x[i - 1u]; mel.y[i] = mel.y[i - 1u];
        mel.type[i] = mel.type[i - 1u]; mel.branch[i] = mel.branch[i - 1u];
        mel.tag[i] = mel.tag[i - 1u];
    }
    mel.x[at] = (int16_t)clampi(x, 10, 230);
    mel.y[at] = (int16_t)clampi(y, 10, 120);
    mel.type[at] = type;
    mel.branch[at] = branch;
    mel.tag[at] = next_tag++;
    mel.n++;
}
static void mel_delete(uint32_t at)
{
    uint32_t i;
    if (mel.n <= 3u || at >= mel.n) return;
    for (i = at; i + 1u < mel.n; i++) {
        mel.x[i] = mel.x[i + 1u]; mel.y[i] = mel.y[i + 1u];
        mel.type[i] = mel.type[i + 1u]; mel.branch[i] = mel.branch[i + 1u];
        mel.tag[i] = mel.tag[i + 1u];
    }
    mel.n--;
}
static void grow_step(void)
{
    uint32_t actions = 1u + (rnd(100u) < set.growrate ? 1u : 0u) +
                       (rnd(100u) < set.growrate / 2u ? 1u : 0u);
    uint32_t a, i;
    press_count++;
    prng_state = hash32(mel.seed, bar_no * 7919u + press_count);
    for (a = 0; a < actions; a++) {
        uint32_t what = rnd(100u);
        if (mel.n >= NN) {              /* graceful pruning at the cap */
            uint32_t victim = rnd(mel.n), tries = 0;
            while (mel.type[victim] == NT_ACCENT && tries++ < 8u)
                victim = rnd(mel.n);
            mel_delete(victim);
        }
        if (what < 38u && mel.n >= 2u) {        /* add node near a neighbour */
            uint32_t src = rnd(mel.n - 1u);
            int32_t nx = (mel.x[src] + mel.x[src + 1u]) / 2 + (int32_t)rnd(17u) - 8;
            int32_t ny = y_from_deg(clampi(mel.deg[src] + (int32_t)rnd(5u) - 2, 0, 12));
            mel_insert(src + 1u, nx, ny, roll_type(0),
                       rnd(100u) < 24u ? (int8_t)(rnd(2u) ? 2 : 4) : 0);
        } else if (what < 52u) {                /* branch / harmony spur */
            uint32_t src = rnd(mel.n);
            mel.branch[src] = mel.branch[src] ? 0 :
                              (int8_t)(rnd(2u) ? 2 : (rnd(2u) ? 4 : -2));
        } else if (what < 64u && mel.n > 3u) {  /* call-and-response copy */
            uint32_t src = rnd(mel.n - 2u), dst = rnd(mel.n);
            int32_t shift = (int32_t)rnd(3u) * 2 - 2;
            int32_t base_x = mel.x[dst];
            for (i = 0; i < 2u && mel.n < NN; i++) {
                int32_t ny = y_from_deg(clampi(mel.deg[src + i] + shift, 0, 12));
                mel_insert(dst + i, base_x + (int32_t)i * 14 + 7, ny,
                           mel.type[src + i], mel.branch[src + i]);
            }
            set_banner("GROW: ANSWER!");
        } else if (what < 76u) {                /* ornament / grace note */
            uint32_t src = 1u + rnd(mel.n - 1u);
            int32_t ny = y_from_deg(clampi(mel.deg[src] +
                                    (rnd(2u) ? SCALE_LEN[set.scale] : 2), 0, 12));
            mel_insert(src, mel.x[src] - 7, ny, NT_NOTE, 0);
        } else if (what < 88u) {                /* type flip */
            uint32_t src = rnd(mel.n);
            mel.type[src] = roll_type(src == 0u);
        } else {                                /* pitch wander */
            uint32_t src = rnd(mel.n);
            mel.y[src] = (int16_t)clampi(mel.y[src] + (int32_t)rnd(25u) - 12,
                                         10, 120);
        }
        mel_derive();
    }
    for (i = 0; i < 4u; i++) {                  /* synth drift (tweak) */
        int32_t d = (int32_t)set.drift[i] +
                    ((int32_t)rnd(7u) - 3) * (1 + (int32_t)set.growrate / 34);
        set.drift[i] = (int8_t)clampi(d, -40, 40);
    }
    if (rnd(100u) < set.growrate / 3u)          /* timbre line creeps too */
        tim_mutate(3, press_count * 31u);
    {                                           /* bubbles grow too */
        uint32_t bi = rnd(BN), bj = rnd(BN);
        bubbles_drift(3, press_count * 47u);
        if (rnd(100u) < 40u && set.bub_density < 90u)
            set.bub_density = (uint8_t)(set.bub_density + 2u);  /* new bubbles */
        if (rnd(100u) < 30u) {                  /* merge: one grows, one shrinks */
            if (bub.r[bi] < 11u) bub.r[bi]++;
            if (bub.r[bj] > 3u) bub.r[bj]--;
            bub.x[bj] = (uint8_t)clampi((bub.x[bi] + bub.x[bj]) / 2, 10, 230);
            bub.y[bj] = (uint8_t)clampi((bub.y[bi] + bub.y[bj]) / 2, 10, 118);
        } else if (rnd(100u) < 30u && bub.r[bi] > 6u) {  /* split */
            bub.r[bi] = (uint8_t)(bub.r[bi] - 2u);
            bub.r[bj] = (uint8_t)(bub.r[bj] + 2u > 11u ? 11u : bub.r[bj] + 2u);
            bub.family[bj] = bub.family[bi];
            bub.x[bj] = (uint8_t)clampi(bub.x[bi] + 18, 10, 230);
            bub.y[bj] = (uint8_t)clampi(bub.y[bi] - 12, 10, 118);
        }
        if (rnd(100u) < 25u)                    /* a bubble changes family */
            bub.family[rnd(BN)] = (uint8_t)rnd(5u);
        par_sync();
    }
    if (set.grow_grid) {                        /* grid grows a cell too */
        uint32_t cell = rnd(16u);
        set.grid[cell] = (uint8_t)((set.grid[cell] + 1u + rnd(3u)) & 3u);
    }
    mel.seed = hash32(mel.seed, bar_no + 0x6A09u);
    mel_derive();
    par_sync();
    pattern_adopt();
}
static void set_grow(uint32_t on)
{
    grow_on = on;
    if (on) {
        set_banner("GROW ON: EVOLVING");
    } else {
        lines_to_set();
        settings_save(&set, sizeof set);
        banner_line("FROZEN ");
    }
}
/* ---- slots: full line + timbre + scale + tweaks ---- */
static void save_slot(void)
{
    uint32_t s = set.slotcur, i;
    lines_to_set();
    set.slot[s].valid = 1;
    set.slot[s].n = mel.n;
    set.slot[s].scale = set.scale;
    set.slot[s].key = set.curkey;
    set.slot[s].timbre_seed = pat.seed;
    for (i = 0; i < mel.n; i++) {
        set.slot[s].x[i] = (uint8_t)mel.x[i];
        set.slot[s].y[i] = (uint8_t)mel.y[i];
        set.slot[s].type[i] = mel.type[i];
        set.slot[s].branch[i] = mel.branch[i];
    }
    for (i = 0; i < 4u; i++) set.slot[s].drift[i] = set.drift[i];
    set.slot[s].prob = set.prob;
    set.slot[s].octjump = set.octjump;
    set.slot[s].humanize = set.humanize;
    set.slot[s].tim_n = pat.n;
    for (i = 0; i < pat.n; i++) {
        set.slot[s].tim_x[i] = (uint8_t)pat.x[i];
        set.slot[s].tim_y[i] = (uint8_t)pat.y[i];
    }
    for (i = 0; i < 16u; i++) set.slot_grid[s][i] = set.grid[i];
    for (i = 0; i < BN; i++) {
        int32_t bx, by;
        bubble_pos(i, &bx, &by);
        set.slot_bub[s].x[i] = (uint8_t)bx; set.slot_bub[s].y[i] = (uint8_t)by;
        set.slot_bub[s].r[i] = bub.r[i]; set.slot_bub[s].family[i] = bub.family[i];
    }
    set.slot_seed[s] = mel.seed;
    set.slot_key[s] = set.curkey;
    set.slot_valid[s] = 1;
    set.slotcur = (uint8_t)((s + 1u) & 7u);
    settings_save(&set, sizeof set);
    {
        char b[28], *p = b;
        p = put(p, "SAVED SLOT ");
        p = put_u(p, s + 1u);
        p = put(p, " LINE-");
        put_u(p, mel.id);
        set_banner(b);
    }
}
static uint32_t recall_cursor;
static void recall_slot(void)
{
    uint32_t i, k;
    for (i = 0; i < 8u; i++) {
        uint32_t s = (recall_cursor + i) & 7u;
        if (set.slot[s].valid && set.slot[s].n >= 3u) {
            recall_cursor = s + 1u;
            set.curkey = set.slot[s].key;
            set.scale = set.slot[s].scale < 4u ? set.slot[s].scale : 0;
            mel.n = set.slot[s].n;
            mel.seed = set.slot_seed[s];
            for (k = 0; k < mel.n; k++) {
                mel.x[k] = clampi(set.slot[s].x[k], 10, 230);
                mel.y[k] = clampi(set.slot[s].y[k], 10, 120);
                mel.type[k] = set.slot[s].type[k] < 6u ? set.slot[s].type[k] : NT_NOTE;
                mel.branch[k] = set.slot[s].branch[k];
                mel.tag[k] = next_tag++;
            }
            pat.n = set.slot[s].tim_n >= 3u && set.slot[s].tim_n <= TN ?
                    set.slot[s].tim_n : 8u;
            pat.seed = set.slot[s].timbre_seed;
            for (k = 0; k < pat.n; k++) {
                pat.x[k] = clampi(set.slot[s].tim_x[k], 10, 230);
                pat.y[k] = clampi(set.slot[s].tim_y[k], 8, 136);
            }
            pat.nchord = 0;
            pat.loop_mask = 0;
            for (k = 0; k < 4u; k++) set.drift[k] = set.slot[s].drift[k];
            set.prob = set.slot[s].prob;
            set.octjump = set.slot[s].octjump;
            set.humanize = set.slot[s].humanize;
            for (k = 0; k < 16u; k++) set.grid[k] = set.slot_grid[s][k];
            if (set.slot_bub[s].r[0]) {
                for (k = 0; k < BN; k++) {
                    bub.x[k] = set.slot_bub[s].x[k];
                    bub.y[k] = set.slot_bub[s].y[k];
                    bub.r[k] = set.slot_bub[s].r[k] ? set.slot_bub[s].r[k] : 5;
                    bub.family[k] = set.slot_bub[s].family[k] < 5u ?
                                    set.slot_bub[s].family[k] : 0;
                    bub.ox[k] = 0; bub.oy[k] = 0; bub.popped[k] = 0;
                }
                bub.seed = hash32(set.slot_seed[s], 0xB0BBu);
            } else bubbles_generate(hash32(set.slot_seed[s], 0xB0BBu));
            tim_derive();
            mel_derive();
            par_sync();
            pattern_adopt();
            {
                char b[28], *p = b;
                p = put(p, "SLOT ");
                p = put_u(p, s + 1u);
                p = put(p, " LINE-");
                put_u(p, mel.id);
                set_banner(b);
            }
            return;
        }
    }
    set_banner("NO SAVED LINES YET");
}
/* ---- EDIT MODE ---- */
static uint32_t preview_note, preview_until;
static void edit_preview(void)
{
    uint32_t note;
    if (set.cursor >= mel.n) set.cursor = 0;
    note = deg_note(deg_from_y(mel.y[set.cursor]));
    if (preview_note && preview_note != note) stop(preview_note);
    play(note, 96);
    preview_note = note;
    preview_until = fm1_ms + 320u;
}
static void edit_add_node(void)
{
    uint32_t c = set.cursor;
    int32_t nx, ny;
    if (mel.n >= NN) { set_banner("LINE FULL (24)"); return; }
    if (c + 1u < mel.n) {
        nx = (mel.x[c] + mel.x[c + 1u]) / 2;
        ny = (mel.y[c] + mel.y[c + 1u]) / 2;
    } else {
        nx = mel.x[c] + 14;
        ny = mel.y[c];
    }
    mel_insert(c + 1u, nx, ny, NT_NOTE, 0);
    mel_derive();
    set.cursor = (uint8_t)(c + 1u);
    if (set.cursor >= mel.n) set.cursor = (uint8_t)(mel.n - 1u);
    pattern_adopt();
    edit_preview();
    set_banner("NODE ADDED");
}
static void edit_delete_node(void)
{
    if (mel.n <= 3u) { set_banner("MIN 3 NODES"); return; }
    mel_delete(set.cursor);
    mel_derive();
    if (set.cursor >= mel.n) set.cursor = (uint8_t)(mel.n - 1u);
    pattern_adopt();
    set_banner("NODE DELETED");
}
static void edit_random_node(void)
{
    uint32_t c = set.cursor;
    press_count++;
    prng_state = hash32(mel.seed, press_count * 104729u + fm1_ms);
    mel.y[c] = (int16_t)(12 + (int32_t)(prng() % 104u));
    mel.type[c] = roll_type(c == 0u);
    mel.branch[c] = (prng() % 100u < 30u) ? (int8_t)((prng() & 1u) ? 2 : 4) : 0;
    mel_derive();
    pattern_adopt();
    edit_preview();
    set_banner("NODE RE-ROLLED");
}
static void cycle_scale(void)
{
    set.scale = (uint8_t)((set.scale + 1u) & 3u);
    mel_derive();
    {
        char s[28], *p = s;
        p = put(p, "SCALE: ");
        put(p, SCALE_NAME[set.scale]);
        set_banner(s);
    }
}

/* ---- screen ---- */
#define C_TXT RGB565(238, 240, 225)
#define C_DIMT RGB565(150, 160, 140)
#define C_ACC RGB565(255, 190, 70)
#define C_LINE_MAIN RGB565(255, 205, 80)
#define C_CHORD RGB565(90, 210, 230)
#define C_NODE RGB565(255, 90, 80)
static uint32_t last_beat_ms, beat_len_ms = 535;
static const char *const NOTE_NAME[12] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
static char *put_note(char *p, uint32_t note)
{
    p = put(p, NOTE_NAME[note % 12u]);
    return put_u(p, note / 12u - 1u);
}
static void draw_header(void)
{
    char s[40], *p;
    lcd_fill(0, 0, 240, 62, RGB565(0, 0, 0));
    p = put(s, "BS LINE BOX  ");
    p = put(p, MODE_NAME[set.mode]);
    if (edit_on) p = put(p, "  EDIT");
    if (grow_on) p = put(p, "  GROW");
    if (grid_on) p = put(p, "  GRID");
    if (word_on) p = put(p, "  WORD");
    *p = 0;
    draw_text_box(0, 2, 240, &FONT_S, s,
                  edit_on ? RGB565(120, 240, 220) :
                  grow_on ? RGB565(160, 255, 140) : C_DIMT, 1);
    if (word_on) {
        char w[WORD_MAX + 1];
        word_to_str(w);
        p = put(s, w[0] ? w : "TYPE!");
        if (word_playing) p = put(p, " >");
        *p = 0;
        draw_text_box(0, 18, 240, &FONT_L, s, RGB565(255, 240, 170), 1);
    } else {
        p = put(s, "LINE-");
        if (mel.id < 1000u) *p++ = '0';
        if (mel.id < 100u) *p++ = '0';
        if (mel.id < 10u) *p++ = '0';
        p = put_u(p, mel.id);
        *p++ = ' ';
        *p++ = set.voice_letter < 26u ? QWERTY_KEYS[set.voice_letter] : '*';
        *p++ = '-';
        p = put(p, WAVE_NAME[set.voice_family]);
        *p = 0;
        draw_text_box(0, 18, 240, &FONT_L, s, family_colour(set.voice_family), 1);
    }
    if (fm1_ms < banner_until && banner[0])
        draw_text_box(0, 46, 240, &FONT_S, banner, C_TXT, 1);
    else if (edit_on && set.cursor < mel.n) {
        char fs[44], *fp = fs;
        fp = put(fp, "NODE ");
        fp = put_u(fp, set.cursor + 1u);
        *fp++ = '/';
        fp = put_u(fp, mel.n);
        *fp++ = ' ';
        fp = put_note(fp, deg_note(mel.deg[set.cursor]));
        *fp++ = ' ';
        fp = put(fp, NT_NAME[mel.type[set.cursor]]);
        fp = put(fp, " STEP");
        put_u(fp, mel.step[set.cursor] + 1u);
        draw_text_box(0, 46, 240, &FONT_S, fs, RGB565(120, 240, 220), 1);
    } else if (grow_on || set.drift[0] || set.drift[1] || set.drift[2]) {
        char fs[44], *fp = fs;
        fp = put(fp, grow_on ? "GROW N" : "DRIFT N");
        fp = put_u(fp, mel.n);
        fp = put(fp, " F");
        fp = put_i(fp, set.drift[0]);
        fp = put(fp, " W");
        fp = put_i(fp, set.drift[1]);
        fp = put(fp, " E");
        put_i(fp, set.drift[2]);
        draw_text_box(0, 46, 240, &FONT_S, fs, RGB565(160, 255, 140), 1);
    } else if (grid_on) {
        static const char *const ROW_NAME[4] = {"ACCENT", "HARM", "BASS", "DRUM"};
        char fs[44], *fp = fs;
        fp = put(fp, "GRID ");
        fp = put(fp, ROW_NAME[set.grid_cursor >> 2]);
        fp = put(fp, " BEAT");
        fp = put_u(fp, (set.grid_cursor & 3u) + 1u);
        fp = put(fp, " LV");
        fp = put_u(fp, set.grid[set.grid_cursor]);
        if (set.grid_mute >> (set.grid_cursor >> 2) & 1u) fp = put(fp, " MUTED");
        *fp = 0;
        draw_text_box(0, 46, 240, &FONT_S, fs, RGB565(255, 210, 90), 1);
    } else if (word_on) {
        char fs[44], *fp = fs;
        fp = put(fp, "PLAY=WORD SEL=PRESET SAVE");
        *fp = 0;
        draw_text_box(0, 46, 240, &FONT_S, fs, RGB565(255, 240, 170), 1);
    } else if (set.page == 5u) {
        char fs[44], *fp = fs;
        fp = put(fp, BUB_MODE_NAME[bub_mode()]);
        fp = put(fp, " BUB");
        fp = put_u(fp, bub_active());
        fp = put(fp, " TWK");
        put_u(fp, set.bub_mix);
        draw_text_box(0, 46, 240, &FONT_S, fs, RGB565(140, 230, 255), 1);
    } else {
        char fs[44], *fp = fs;
        fp = put(fp, SCALE_NAME[set.scale]);
        fp = put(fp, " MORPH");
        fp = put_u(fp, set.waveblend);
        fp = put(fp, " PWM");
        fp = put_u(fp, set.pwm);
        fp = put(fp, " FOLD");
        fp = put_u(fp, set.fold);
        *fp = 0;
        draw_text_box(0, 46, 240, &FONT_S, fs, family_colour(set.voice_family), 1);
    }
}
static void draw_footer(void)
{
    char s[48], *p = s;
    if (word_on) {
        p = put(p, "TYPE ARP=DEL FX=CLR ENV=HOLD");
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(255, 240, 170), 1);
    } else if (edit_on) {
        p = put(p, "SEL PITCH TIME TYPE");
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(120, 240, 220), 1);
    } else if (grid_on) {
        p = put(p, "KEYS=TOGGLE ARP=RND FX=CLR");
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(255, 210, 90), 1);
    } else if (set.page == 0u) {
        p = put(p, "DENS"); p = put_u(p, set.density);
        p = put(p, " WILD"); p = put_u(p, set.wild);
        p = put(p, " MUT"); p = put_u(p, set.mutstep);
        p = put(p, " BRIT"); put_u(p, set.bright);
        draw_text_box(0, 208, 240, &FONT_S, s, C_ACC, 1);
    } else if (set.page == 1u) {                /* WAVE page */
        p = put(p, "MORF"); p = put_u(p, set.waveblend);
        p = put(p, " PWM"); p = put_u(p, set.pwm);
        p = put(p, " FOLD"); p = put_u(p, set.fold);
        p = put(p, " TILT"); put_u(p, set.tilt);
        draw_text_box(0, 208, 240, &FONT_S, s, family_colour(set.voice_family), 1);
    } else if (set.page == 2u) {                /* SYNTH page */
        p = put(p, "FILT"); p = put_u(p, set.filter);
        p = put(p, " DECY"); p = put_u(p, set.decay);
        p = put(p, " NOIS"); p = put_u(p, set.noise);
        p = put(p, " BRIT"); put_u(p, set.bright);
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(255, 150, 210), 1);
    } else if (set.page == 3u) {                /* GROOVE page */
        p = put(p, "TEMPO"); p = put_u(p, set.tempo);
        p = put(p, " HARM"); p = put_u(p, set.arpamt);
        p = put(p, " ECHO"); p = put_u(p, set.echo);
        p = put(p, " SWNG"); put_u(p, set.swing);
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(120, 240, 220), 1);
    } else if (set.page == 4u) {
        p = put(p, "GROW"); p = put_u(p, set.growrate);
        p = put(p, " PROB"); p = put_u(p, set.prob);
        p = put(p, " OCTJ"); p = put_u(p, set.octjump);
        p = put(p, " HUM"); put_u(p, set.humanize);
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(160, 255, 140), 1);
    } else {                                    /* BUBBLE page */
        p = put(p, "DENS"); p = put_u(p, set.bub_density);
        p = put(p, " TWK"); p = put_u(p, set.bub_mix);
        p = put(p, " SIZE"); p = put_u(p, set.bub_size);
        p = put(p, " ");
        put(p, BUB_MODE_NAME[bub_mode()] + 4);
        draw_text_box(0, 208, 240, &FONT_S, s, RGB565(140, 230, 255), 1);
    }
    p = put(s, clk_run ? "> " : "|| ");
    p = put_u(p, clk_ext() ? (clock_bpm10() + 5u) / 10u : set.tempo);
    p = put(p, clk_ext() ? "BPM* " : "BPM ");
    p = put(p, set.outmode == 0u ? "MIX " : set.outmode == 1u ? "SPLIT " :
               set.outmode == 2u ? "DRUMS " : "SYNTH ");
    p = put(p, MODE_NAME[set.mode]);
    p = put(p, " OCT");
    *p++ = (int8_t)set.oct < 0 ? '-' : '+';
    *p++ = (char)('0' + ((int8_t)set.oct < 0 ? -(int8_t)set.oct : (int8_t)set.oct));
    *p = 0;
    draw_text_box(0, 224, 240, &FONT_S, s, C_DIMT, 1);
}
static uint16_t node_colour(uint8_t type)
{
    switch (type) {
    case NT_REST: return RGB565(120, 130, 120);
    case NT_TIE: return RGB565(110, 160, 255);
    case NT_ACCENT: return RGB565(255, 255, 255);
    case NT_GLIDE: return RGB565(120, 255, 160);
    case NT_LOOP: return RGB565(255, 150, 210);
    default: return C_NODE;
    }
}
static uint16_t deg_colour(int32_t deg)
{   /* melody segments coloured by pitch height */
    static const uint16_t PAL[13] = {
        RGB565(90,140,255), RGB565(80,190,255), RGB565(80,230,230),
        RGB565(90,255,190), RGB565(130,255,140), RGB565(190,255,110),
        RGB565(240,240,90), RGB565(255,205,70), RGB565(255,165,60),
        RGB565(255,125,70), RGB565(255,95,110), RGB565(255,90,170),
        RGB565(230,120,255)};
    return PAL[clampi(deg, 0, 12)];
}
static uint16_t row_colour(uint32_t row)
{
    static const uint16_t RC[4] = {
        RGB565(255,190,70), RGB565(255,110,190),
        RGB565(100,170,255), RGB565(120,255,150)};
    return RC[row & 3u];
}
static void draw_grid_stage(void)
{
    uint32_t row, col, i;
    cv_begin(240, 144, RGB565(16, 34, 26));
    for (row = 0; row < 4u; row++)
        for (col = 0; col < 4u; col++) {
            uint32_t cell = row * 4u + col;
            uint32_t lvl = set.grid[cell];
            int32_t x = 34 + (int32_t)col * 50, y = 6 + (int32_t)row * 29;
            uint16_t rc = row_colour(row);
            int muted = (set.grid_mute >> row & 1u) != 0;
            cv_rect(x, y, 46, 25, RGB565(24, 48, 38));
            if (lvl && !muted) {
                int32_t h = 6 + (int32_t)lvl * 6;
                cv_rect(x + 3, y + 25 - h, 40, h - 3, rc);
                for (i = 0; i < lvl; i++)
                    cv_rect(x + 6 + (int32_t)i * 13, y + 4, 9, 5,
                            RGB565(255, 255, 255));
            }
            if (muted) {
                cv_line(x + 4, y + 4, x + 42, y + 21, RGB565(200, 80, 80));
                cv_line(x + 42, y + 4, x + 4, y + 21, RGB565(200, 80, 80));
            }
            if (clk_run && (seq_step >> 2) == col)
                cv_rect(x, y, 46, 3, RGB565(255, 255, 255));
            if (cell == set.grid_cursor) {
                cv_rect(x - 2, y - 2, 50, 2, RGB565(255, 255, 255));
                cv_rect(x - 2, y + 25, 50, 2, RGB565(255, 255, 255));
                cv_rect(x - 2, y - 2, 2, 29, RGB565(255, 255, 255));
                cv_rect(x + 48, y - 2, 2, 29, RGB565(255, 255, 255));
            }
        }
    for (row = 0; row < 4u; row++)             /* row colour chips */
        cv_rect(6, 10 + (int32_t)row * 29, 20, 17, row_colour(row));
    cv_rect(0, 124, 240, 20, RGB565(8, 18, 14));
    cv_rect(0, 133, 240, 1, RGB565(40, 80, 60));
    for (i = 0; i + 1u < 240u; i++) {
        int32_t a = scope_buf[(scope_pos + i) % 240u] / 4096;
        int32_t b = scope_buf[(scope_pos + i + 1u) % 240u] / 4096;
        cv_line((int32_t)i, 133 - clampi(a, -8, 8),
                (int32_t)i + 1, 133 - clampi(b, -8, 8),
                family_colour(set.voice_family));
    }
    cv_blit(0, 62);
}

static void draw_bubble(int32_t cx, int32_t cy, int32_t r, uint16_t col, int popping)
{
    int32_t a;
    if (popping) r += 3;
    for (a = 0; a < 20; a++) {
        uint32_t ph = (uint32_t)a * 214748365u;
        int32_t px = cx + (sine(ph) * r >> 15);
        int32_t py = cy + (sine(ph + 0x40000000u) * r >> 15);
        cv_rect(px - 1, py - 1, 3, 3, popping ? RGB565(255,255,255) : col);
    }
    cv_rect(cx - r / 3, cy - r / 3, 3, 3, RGB565(255, 255, 255)); /* shine */
    if (popping) cv_rect(cx - 2, cy - 2, 5, 5, col);
}
static void draw_bubbles(void)
{
    uint32_t i, n = bub_active();
    for (i = 0; i < n; i++) {
        int32_t x, y;
        bubble_pos(i, &x, &y);
        draw_bubble(x, y, (int32_t)bubble_radius(i),
                    family_colour(bub.family[i]),
                    fm1_ms < bub.pop_until[i]);
    }
}
static void draw_word_letters(void)
{
    uint32_t i, r, c;
    int32_t x0 = 120 - (int32_t)(set.word_len ? set.word_len : 1u) * 10;
    for (i = 0; i < set.word_len; i++) {
        uint32_t key = set.word[i];
        uint32_t li = (uint32_t)(QWERTY_KEYS[key] - 'A');
        int32_t x = x0 + (int32_t)i * 20;
        int cur = word_playing && word_idx == (i + 1u) % (set.word_len ? set.word_len : 1u);
        if (cur) cv_rect(x - 3, 5, 19, 34, RGB565(255, 255, 255));
        for (r = 0; r < 7u; r++)
            for (c = 0; c < 5u; c++)
                if (GLYPH[li][r] >> (4u - c) & 1u)
                    cv_rect(x + (int32_t)c * 3, 8 + (int32_t)r * 4, 3, 3,
                            family_colour(letter_family(key)));
    }
}
static void draw_stage(void)
{
    uint32_t i, gx, gy;
    if (grid_on) { draw_grid_stage(); return; }
    int flash = fm1_ms < press_flash_until;
    int beat_pulse = clk_run && (fm1_ms - last_beat_ms) < 130u;
    uint16_t main_col = flash ? RGB565(255, 240, 170) : C_LINE_MAIN;
    cv_begin(240, 144, RGB565(16, 34, 26));            /* electronic-box PCB green */
    for (gx = 12; gx < 240u; gx += 12u)                /* graph-paper grid */
        for (gy = 12; gy < 124u; gy += 12u)
            cv_rect((int32_t)gx, (int32_t)gy, 2, 2, RGB565(34, 62, 48));
    for (i = 0; i <= 12u; i++) {                       /* scale degree lines */
        int32_t y = y_from_deg((int32_t)i);
        cv_rect(6, y, 228, 1, (i % SCALE_LEN[set.scale]) == 0u ?
                RGB565(64, 110, 84) : RGB565(38, 70, 54));
    }
    cv_rect(6, 6, 228, 2, RGB565(52, 92, 70));
    cv_rect(6, 6, 2, 118, RGB565(52, 92, 70));
    cv_rect(232, 6, 2, 118, RGB565(52, 92, 70));
    for (i = 0; i < pat.nchord; i++)                   /* timbre chord lines */
        cv_line(pat.x[pat.chord_a[i]], pat.y[pat.chord_a[i]] * 124 / 144,
                pat.x[pat.chord_b[i]], pat.y[pat.chord_b[i]] * 124 / 144,
                RGB565(50, 110, 125));
    for (i = 0; i + 1u < pat.n; i++)                   /* TIMBRE line: family colour */
        cv_line(pat.x[i], pat.y[i] * 124 / 144,
                pat.x[i + 1u], pat.y[i + 1u] * 124 / 144,
                family_colour(set.voice_family));
    for (i = 0; i < pat.n; i++)
        if (pat.loop_mask >> i & 1u)
            cv_rect(pat.x[i] - 3, pat.y[i] * 124 / 144 - 3, 6, 6,
                    RGB565(255, 150, 210));
    for (i = 0; i < mel.n; i++)                        /* branch spurs */
        if (mel.branch[i]) {
            int32_t by = y_from_deg(mel.deg[i] + mel.branch[i]);
            cv_line(mel.x[i], mel.y[i], mel.x[i] + 10, by, RGB565(255, 150, 210));
            cv_rect(mel.x[i] + 8, by - 2, 4, 4, RGB565(255, 150, 210));
        }
    for (i = 0; i + 1u < mel.n; i++) {                 /* MELODY line, thick, pitch-coloured */
        uint16_t seg_col = flash ? main_col : deg_colour(mel.deg[i]);
        cv_line(mel.x[i], mel.y[i] - 1, mel.x[i + 1], mel.y[i + 1] - 1, seg_col);
        cv_line(mel.x[i], mel.y[i], mel.x[i + 1], mel.y[i + 1], seg_col);
        cv_line(mel.x[i], mel.y[i] + 1, mel.x[i + 1], mel.y[i + 1] + 1, seg_col);
    }
    draw_bubbles();                             /* twinkle bubbles on lines */
    if (word_on) {
        cv_rect(0, 4, 240, 40, RGB565(8, 18, 14));
        draw_word_letters();
    }
    if (!word_on) {   /* big typed letter + wave morph bar + chips */
        uint32_t li = set.voice_letter < 26u ?
            (uint32_t)(QWERTY_KEYS[set.voice_letter] - 'A') : 26u;
        uint32_t r, c, fam;
        for (r = 0; r < 7u; r++)
            for (c = 0; c < 5u; c++)
                if (GLYPH[li][r] >> (4u - c) & 1u)
                    cv_rect(8 + (int32_t)c * 4, 8 + (int32_t)r * 4, 3, 3,
                            family_colour(set.voice_family));
        for (fam = 0; fam < 5u; fam++)          /* morph bar segments */
            cv_rect(150 + (int32_t)fam * 17, 8, 15, 6, family_colour(fam));
        cv_rect(150 + (int32_t)set.waveblend * 83 / 100, 6, 3, 10,
                RGB565(255, 255, 255));
        for (i = 0; i < 8u; i++) {              /* library colour chips */
            uint16_t cc = set.lib[i].valid ?
                family_colour(set.lib[i].family) : RGB565(40, 60, 50);
            cv_rect(150 + (int32_t)i * 11, 18, 8, 8, cc);
        }
        for (i = 0; i < 8u; i++) {              /* grid slot chips */
            uint16_t cc = set.grid_slot_valid[i] ?
                RGB565(255, 210, 90) : RGB565(40, 60, 50);
            cv_rect(150 + (int32_t)i * 11, 29, 8, 5, cc);
        }
    }
    if (clk_run) {                                     /* playhead */
        int32_t px = 10 + (int32_t)(seq_step & 15u) * 221 / 16;
        cv_rect(px, 6, 2, 118, RGB565(255, 255, 255));
    }
    for (i = 0; i < mel.n; i++) {
        int32_t r = mel.type[i] == NT_ACCENT ? 5 : beat_pulse ? 5 : 4;
        if ((int32_t)i == sounding_node && fm1_ms < sounding_until)
            cv_rect(mel.x[i] - 8, mel.y[i] - 8, 16, 16, RGB565(255, 255, 255));
        if (mel.type[i] == NT_LOOP) {
            int32_t a;
            for (a = 0; a < 24; a++) {
                int32_t cx = mel.x[i] + (sine((uint32_t)a * 178956970u) >> 12);
                int32_t cy = mel.y[i] + (sine((uint32_t)a * 178956970u + 0x40000000u) >> 12);
                cv_rect(cx - 1, cy - 1, 3, 3, RGB565(255, 150, 210));
            }
        }
        cv_rect(mel.x[i] - r, mel.y[i] - r, 2 * r, 2 * r, node_colour(mel.type[i]));
        if (mel.type[i] != NT_REST)
            cv_rect(mel.x[i] - 2, mel.y[i] - 2, 4, 4, RGB565(255, 240, 220));
    }
    if (edit_on && set.cursor < mel.n) {               /* edit cursor brackets */
        int32_t cx = mel.x[set.cursor], cy = mel.y[set.cursor];
        uint16_t cc = RGB565(120, 240, 220);
        cv_rect(cx - 11, cy - 11, 7, 2, cc); cv_rect(cx - 11, cy - 11, 2, 7, cc);
        cv_rect(cx + 5, cy - 11, 7, 2, cc);  cv_rect(cx + 10, cy - 11, 2, 7, cc);
        cv_rect(cx - 11, cy + 10, 7, 2, cc); cv_rect(cx - 11, cy + 5, 2, 7, cc);
        cv_rect(cx + 5, cy + 10, 7, 2, cc);  cv_rect(cx + 10, cy + 5, 2, 7, cc);
    }
    /* oscilloscope strip: the actual output waveform */
    cv_rect(0, 124, 240, 20, RGB565(8, 18, 14));
    cv_rect(0, 133, 240, 1, RGB565(40, 80, 60));
    for (i = 0; i + 1u < 240u; i++) {
        int32_t a = scope_buf[(scope_pos + i) % 240u] / 4096;
        int32_t b = scope_buf[(scope_pos + i + 1u) % 240u] / 4096;
        cv_line((int32_t)i, 133 - clampi(a, -8, 8),
                (int32_t)i + 1, 133 - clampi(b, -8, 8),
                family_colour(set.voice_family));
    }
    cv_blit(0, 62);
}
static uint32_t idle_ok;
static void app_idle(void)
{
    if (idle_ok) midi_poll(1);
}

/* ---- external MIDI control (Koala/DAW, channel 1) ---- */
static uint32_t midi_cc21_hi, midi_cc34_prev, midi_cc40_hi;
static void midi_apply_poll(void)
{
    while (midi_qr != midi_qw) {
        uint32_t type = midi_q[midi_qr % 128u][0];
        uint32_t a = midi_q[midi_qr % 128u][1];
        uint32_t b = midi_q[midi_qr % 128u][2];
        midi_qr++;
        midi_last_ms = fm1_ms;
        midi_seq++;
        midi_dirty_flag = 1;
        if (type == 1u) {                              /* PC 0..7 presets */
            if (a < 8u) load_preset(a);
            continue;
        }
        switch (a) {
        case 20: set.wild = (uint8_t)(b * 100u / 127u); break;
        case 21:
            if (b >= 64u && !midi_cc21_hi) {
                midi_cc21_hi = 1;
                press_count++;
                mel_mutate(1 + (int32_t)set.mutstep / 9, press_count * 131u);
                tim_mutate(1 + (int32_t)set.mutstep / 12, press_count * 137u);
                pattern_adopt();
                banner_line("MUTATE ");
            } else if (b < 64u) midi_cc21_hi = 0;
            break;
        case 22: set.density = (uint8_t)(b * 100u / 127u); break;
        case 23: set.waveblend = (uint8_t)(b * 100u / 127u); break;
        case 24: set.filter = (uint8_t)(b * 100u / 127u); break;
        case 25: set.decay = (uint8_t)(b * 100u / 127u); break;
        case 26: set.noise = (uint8_t)(b * 100u / 127u); break;
        case 27: set.arpamt = (uint8_t)(b * 100u / 127u); break;
        case 28: set.echo = (uint8_t)(b * 100u / 127u); break;
        case 29: set.swing = (uint8_t)(b * 80u / 127u); break;
        case 30: set.outmode = (uint8_t)(b >> 5); set_banner(OUT_NAME[set.outmode]); break;
        case 31:
            if (b >= 64u && !clk_run) clock_start();
            else if (b < 64u && clk_run) clock_stop();
            break;
        case 32: {
            uint32_t m = b >> 5;
            if (m != set.mode) {
                set.mode = (uint8_t)m;
                char s2[28], *p = s2;
                p = put(p, "SWITCH: ");
                put(p, MODE_NAME[set.mode]);
                set_banner(s2);
            }
            break; }
        case 33:                                        /* GROW on/off */
            if ((b >= 64u) != (grow_on != 0u)) set_grow(b >= 64u);
            break;
        case 34:                                        /* randomize zones */
            if (b > 0u && midi_cc34_prev == 0u) {
                if (b < 43u) randomize_melody();
                else if (b < 85u) randomize_timbre();
                else algorithm_surprise();
            }
            midi_cc34_prev = b;
            break;
        case 35: set.prob = (uint8_t)(b * 100u / 127u); break;
        case 36: {
            uint32_t sc = b >> 5;
            if (sc != set.scale) {
                set.scale = (uint8_t)sc;
                mel_derive();
                char s2[28], *p = s2;
                p = put(p, "SCALE: ");
                put(p, SCALE_NAME[set.scale]);
                set_banner(s2);
            }
            break; }
        case 37: set.growrate = (uint8_t)(b * 100u / 127u); break;
        case 38: set.octjump = (uint8_t)(b * 100u / 127u); break;
        case 39: set.humanize = (uint8_t)(b * 100u / 127u); break;
        case 40:                                        /* EDIT toggle */
            if (b >= 64u && !midi_cc40_hi) {
                midi_cc40_hi = 1;
                edit_on = !edit_on;
                set_banner(edit_on ? "EDIT MODE" : "EDIT OFF");
            } else if (b < 64u) midi_cc40_hi = 0;
            break;
        case 41: set.pwm = (uint8_t)(b * 100u / 127u); break;
        case 42: set.fold = (uint8_t)(b * 100u / 127u); break;
        case 43: set.tilt = (uint8_t)(b * 100u / 127u); break;
        case 44: {                              /* wave family zones */
            uint32_t fam = b * 5u / 128u;
            if (fam != set.voice_family) {
                set.voice_family = (uint8_t)fam;
                set.waveblend = (uint8_t)(fam == WF_LINE ? 100 : fam * 25u);
                voice_banner("WAVE ", 0);
            }
            break; }
        case 45: {                              /* library recall zones */
            static uint32_t cc45_last = 99u;
            uint32_t s = b >> 4;
            if (s != cc45_last) { cc45_last = s; recall_library_at(s); }
            break; }
        case 46:                                /* grid randomize trigger */
            if (b >= 64u) grid_randomize();
            break;
        case 47:                                /* grid mode on/off */
            grid_on = b >= 64u;
            set_banner(grid_on ? "GRID MODE" : "LINE MODE");
            break;
        case 48: set.grow_grid = b >= 64u; break;
        case 49: if (b >= 64u) grid_clear(); break;
        case 50: if (b >= 64u) save_library(); break;
        case 51: set.bub_density = (uint8_t)(b * 100u / 127u); break;
        case 52: set.bub_mix = (uint8_t)(b * 100u / 127u); break;
        case 53: set.bub_size = (uint8_t)(b * 100u / 127u); break;
        case 54: {                              /* bubble mode zones */
            uint32_t m = b >> 5;
            if (m != bub_mode()) {
                set.bub_mode_val = (uint8_t)(m * 25u + 12u);
                set_banner(BUB_MODE_NAME[m]);
            }
            break; }
        case 55: if (b >= 64u) bubbles_randomize(); break;
        case 56: if (b >= 64u) bubbles_trigger(set.curkey); break;
        case 57:                                /* word mode on/off */
            if ((b >= 64u) != (word_on != 0u)) word_toggle_mode();
            break;
        case 58: {                              /* word play toggle */
            static uint32_t cc58_hi;
            if (b >= 64u && !cc58_hi) { cc58_hi = 1; word_play_toggle(); }
            else if (b < 64u) cc58_hi = 0;
            break; }
        case 59: {                              /* word preset zones */
            static uint32_t cc59_last = 99u;
            uint32_t w = b >> 4;
            if (w != cc59_last) { cc59_last = w; word_set_preset(w); }
            break; }
        case 60: if (b >= 64u) word_save_slot(); break;
        case 61: {                              /* word recall zones */
            static uint32_t cc61_last = 99u;
            uint32_t w = b >> 4;
            if (w != cc61_last) {
                cc61_last = w;
                if (set.word_slot[w].valid) {
                    word_recall_cursor = w;
                    word_recall_slot();
                }
            }
            break; }
        default: break;
        }
        par_sync();
    }
}

#define KEY0 53u
static uint32_t btn_down_ms[14];
static uint8_t btn_fired[14];
static uint32_t last_bar;
static void app_main(void)
{
    uint32_t prev = 0, k, dirty = 0, t_change = 0, last_draw = 0, last_beat = 0, beat_ms = 0;
    uint32_t head_drawn = ~0u, foot_drawn = ~0u;
    uint8_t held[27] = {0};
    int migrated = 0;

    set_defaults();
    if (settings_load(&set, sizeof set) == 0 && set.ver == SET_VER) {
        /* current format */
    } else if (settings_load(&set, SET_V3_SIZE) == 0 && set.ver == 3u) {
        migrated = 3;                   /* 0.3 settings: append bubbles/word */
    } else if (settings_load(&set, SET_V2_SIZE) == 0 && set.ver == 2u) {
        migrated = 2;                   /* 0.2 settings: append 0.3 fields */
    } else if (settings_load(&set, SET_OLD_SIZE) == 0 && set.ver == 1u) {
        migrated = 1;                   /* 0.1 settings: keep knobs/slots */
    } else {
        set_defaults();
        dirty = 1;
    }
    if (migrated == 2) {                /* derive 0.3 voice/grid from 0.2 */
        uint32_t i;
        set.voice_letter = set.curkey;
        set.voice_family = (uint8_t)letter_family(set.curkey);
        set.waveblend = (uint8_t)(set.waveblend < 50u ?
            set.waveblend * 2u : 75u + (set.waveblend - 50u) / 2u);
        for (i = 0; i < 16u; i++) set.grid[i] = GRID_PRESETS[set.preset & 7u][i];
    }
    set.ver = SET_VER;
    set_check();
    par_sync();
    clk_tempo = set.tempo;
    clock_set_sync(0);
    midi_ch = 1;
    lb_rng ^= fm1_ms + 0x9E3779B9u;
    if (migrated == 3) {                /* keep 0.3 lines/slots/library/grid */
        if (!lines_from_set()) {
            pat_generate(set.cur_seed, set.curkey);
            lines_to_set();
        }
        bubbles_generate(hash32(mel.seed ^ pat.seed, 0xB0BBu));
        lines_to_set();
        settings_save(&set, sizeof set);
    } else if (migrated) {
        uint32_t s;
        pat_generate(set.cur_seed, set.curkey);
        lines_to_set();
        for (s = 0; s < 8u; s++)
            if (set.slot_valid[s]) {    /* convert 0.1 seed slots to lines */
                uint32_t keep_n;
                pat_generate(set.slot_seed[s], set.slot_key[s]);
                set.slotcur = (uint8_t)s;
                keep_n = mel.n;
                (void)keep_n;
                save_slot();
            }
        set.slotcur = 0;
        pat_generate(set.cur_seed, set.curkey);
        apply_voice_letter(set.curkey, 0);
        lines_to_set();
        settings_save(&set, sizeof set);
    } else if (!lines_from_set()) {
        pat_generate(set.cur_seed, set.curkey);
        lines_to_set();
    }
    if (set.cursor >= mel.n) set.cursor = 0;

    lcd_fill(0, 0, 240, 240, RGB565(0, 0, 0));
    draw_header();
    draw_footer();

    for (;;) {
        uint32_t keys, down, up, rel, b;
        int32_t oct = (int8_t)set.oct, e;
        uint32_t base = (uint32_t)((int32_t)KEY0 + 12 * oct);

        if (mirror_poll()) { lcd_fill(0, 0, 240, 240, RGB565(0, 0, 0)); head_drawn = foot_drawn = ~0u; last_draw = 0; }
        if (backup_poll()) { platform_poll(); continue; }
        platform_poll();
        clock_poll();

        keys = fm1_in.notes;
        down = keys & ~prev;
        up = prev & ~keys;
        prev = keys;
        for (k = 0; k < 27u; k++) {
            if (down >> k & 1u) {
                uint32_t note = deg_note((int32_t)k * SCALE_LEN[set.scale] / 7);
                held[k] = (uint8_t)note;
                if (grid_on && k < 16u) {              /* 4x4 pads: cycle level */
                    set.grid_cursor = (uint8_t)k;
                    set.grid[k] = (uint8_t)((set.grid[k] + 1u) & 3u);
                    press_flash_until = fm1_ms + 220u;
                } else
                    pattern_key_press(k);              /* typed letter -> sound */
                panel_note = 1;
                key_note(1, held[k], 110);
                panel_note = 0;
                dirty = 1; t_change = fm1_ms;
            }
            if (up >> k & 1u) {
                panel_note = 1;
                key_note(0, held[k], 0);
                panel_note = 0;
            }
        }
        (void)base;

        b = fm1_input_edges(&rel);
        /* tap/hold buttons: EDIT, FX, LFO, HOME */
        {
            static const uint8_t hold_btn[9] = {BTN_EDIT, BTN_FX, BTN_LFO, BTN_HOME,
                                                BTN_SEL, BTN_SAVE, BTN_SEQ,
                                                BTN_ENV, BTN_ARP};
            uint32_t hi;
            for (hi = 0; hi < 9u; hi++) {
                uint32_t id = hold_btn[hi];
                if (b & (1u << id)) {
                    btn_down_ms[id] = fm1_ms;
                    btn_fired[id] = 0;
                }
                if (!btn_fired[id] && (fm1_in.buttons >> id & 1u) &&
                    fm1_ms - btn_down_ms[id] >= 550u) {
                    btn_fired[id] = 1;
                    if (id == BTN_EDIT) {
                        edit_on = !edit_on;
                        if (edit_on && set.cursor >= mel.n) set.cursor = 0;
                        set_banner(edit_on ? "EDIT MODE" : "EDIT OFF");
                        if (!edit_on) { lines_to_set(); settings_save(&set, sizeof set); }
                    } else if (id == BTN_FX) {
                        randomize_timbre();
                    } else if (id == BTN_LFO) {
                        set_grow(!grow_on);
                    } else if (id == BTN_HOME) {
                        cycle_scale();
                    } else if (id == BTN_SEL) {
                        grid_on = !grid_on;
                        set_banner(grid_on ? "GRID MODE" : "LINE MODE");
                    } else if (id == BTN_SAVE) {
                        save_library();         /* save letter sound */
                    } else if (id == BTN_SEQ) {
                        recall_library();       /* use saved sound */
                    } else if (id == BTN_ENV) {
                        word_toggle_mode();     /* WORD MODE */
                    } else if (id == BTN_ARP) {
                        bubbles_randomize();    /* bubbles only */
                    }
                    dirty = 1; t_change = fm1_ms;
                }
                if ((rel & (1u << id)) && !btn_fired[id]) {
                    if (id == BTN_EDIT) {
                        if (edit_on) {
                            edit_on = 0;
                            lines_to_set();
                            settings_save(&set, sizeof set);
                            set_banner("EDIT OFF");
                        } else {
                            set.page = (uint8_t)((set.page + 1u) % 6u);
                            set_banner(set.page == 0u ? "KNOBS: LINE" :
                                       set.page == 1u ? "KNOBS: WAVE" :
                                       set.page == 2u ? "KNOBS: SYNTH" :
                                       set.page == 3u ? "KNOBS: GROOVE" :
                                       set.page == 4u ? "KNOBS: FUN" : "KNOBS: BUBBLE");
                        }
                    } else if (id == BTN_FX) {
                        if (word_on) { set.word_len = 0; word_banner("WORD: "); }
                        else if (edit_on) edit_random_node();
                        else if (grid_on) grid_clear();
                        else randomize_melody();
                    } else if (id == BTN_LFO) {
                        weird_mutate();
                    } else if (id == BTN_HOME) {
                        if (grid_on) {
                            set.grow_grid ^= 1u;
                            set_banner(set.grow_grid ? "GROW GRID ON" : "GROW GRID OFF");
                        } else {
                            set.density = 55; set.wild = 55; set.mutstep = 35; set.bright = 55;
                            set.filter = 55; set.decay = 55; set.noise = 45;
                            set.pwm = 50; set.fold = 0; set.tilt = 50;
                            set.waveblend = (uint8_t)(set.voice_family == WF_LINE ?
                                100 : set.voice_family * 25u);
                            set.arpamt = 55; set.echo = 40; set.swing = 12;
                            set.growrate = 55; set.prob = 92; set.octjump = 8; set.humanize = 25;
                            set.bub_density = 55; set.bub_mix = 65; set.bub_size = 55;
                            set.drift[0] = set.drift[1] = set.drift[2] = set.drift[3] = 0;
                            par_sync();
                            set_banner("KNOBS RESET");
                        }
                    } else if (id == BTN_SEL) {
                        if (word_on) {
                            word_set_preset(set.word_preset + 1u);
                        } else if (edit_on) {
                            cycle_scale();
                        } else {
                            set.mode = (uint8_t)((set.mode + 1u) & 3u);
                            char s2[28], *p2 = s2;
                            p2 = put(p2, "SWITCH: ");
                            put(p2, MODE_NAME[set.mode]);
                            set_banner(s2);
                        }
                    } else if (id == BTN_SAVE) {
                        if (word_on) word_save_slot();
                        else if (grid_on) save_grid_slot();
                        else save_slot();
                    } else if (id == BTN_SEQ) {
                        if (word_on) word_recall_slot();
                        else if (edit_on) edit_delete_node();
                        else if (grid_on) recall_grid_slot();
                        else recall_slot();
                    } else if (id == BTN_ENV) {
                        if (grid_on) {
                            set.grid_mute ^= (uint8_t)(1u << (set.grid_cursor >> 2));
                            set_banner((set.grid_mute >> (set.grid_cursor >> 2)) & 1u ?
                                       "ROW MUTED" : "ROW ON");
                        } else {
                            set.drums ^= 1u; par_sync();
                            set_banner(set.drums ? "DRUMS ON" : "DRUMS OFF");
                        }
                    } else if (id == BTN_ARP) {
                        if (word_on) {
                            if (set.word_len) set.word_len--;
                            word_banner("WORD: ");
                        }
                        else if (edit_on) edit_add_node();
                        else if (grid_on) grid_randomize();
                        else load_preset(set.preset + 7u);
                    }
                    dirty = 1; t_change = fm1_ms;
                }
            }
        }
        if (b & (1u << BTN_GLO)) {
            set.outmode = (uint8_t)((set.outmode + 1u) & 3u);
            par_sync();
            set_banner(OUT_NAME[set.outmode]);
            dirty = 1; t_change = fm1_ms;
        }
        if (b & (1u << BTN_PLAY)) {
            if (word_on) word_play_toggle();
            else clock_toggle();
            dirty = 1; t_change = fm1_ms;
        }
        if (b & (1u << BTN_REC)) { clock_tap(); set.tempo = (uint8_t)clk_tempo; dirty = 1; t_change = fm1_ms; }
        if (b & (1u << BTN_OCT_DOWN) && oct > -2) { set.oct = (uint8_t)(oct - 1); dirty = 1; t_change = fm1_ms; }
        if (b & (1u << BTN_OCT_UP) && oct < 2) { set.oct = (uint8_t)(oct + 1); dirty = 1; t_change = fm1_ms; }

        if (grid_on && !edit_on) {
            int32_t e1 = fm1_enc_take(ENC_KNOB1);
            int32_t e2 = fm1_enc_take(ENC_KNOB2);
            int32_t e3 = fm1_enc_take(ENC_KNOB3);
            int32_t e4 = fm1_enc_take(ENC_KNOB4);
            int32_t row = set.grid_cursor >> 2, col = set.grid_cursor & 3u;
            if (e1) col = clampi(col + e1, 0, 3);
            if (e2) row = clampi(row + e2, 0, 3);
            set.grid_cursor = (uint8_t)(row * 4 + col);
            if (e3)
                set.grid[set.grid_cursor] = (uint8_t)clampi(
                    (int32_t)set.grid[set.grid_cursor] + e3, 0, 3);
            if (e4) set.grid_mute ^= (uint8_t)(1u << row);
            if (e1 || e2 || e3 || e4) { dirty = 1; t_change = fm1_ms; }
        } else if (edit_on) {
            int32_t e1 = fm1_enc_take(ENC_KNOB1);
            int32_t e2 = fm1_enc_take(ENC_KNOB2);
            int32_t e3 = fm1_enc_take(ENC_KNOB3);
            int32_t e4 = fm1_enc_take(ENC_KNOB4);
            if (e1) {
                int32_t c = (int32_t)set.cursor + e1;
                set.cursor = (uint8_t)clampi(c, 0, (int32_t)mel.n - 1);
                edit_preview();
                dirty = 1; t_change = fm1_ms;
            }
            if (e2 && set.cursor < mel.n) {
                mel.y[set.cursor] = (int16_t)clampi(
                    mel.y[set.cursor] - e2 * 5, 10, 120);
                mel_derive();
                lines_to_set();
                edit_preview();
                dirty = 1; t_change = fm1_ms;
            }
            if (e3 && set.cursor < mel.n) {
                uint16_t tg = mel.tag[set.cursor];
                uint32_t i;
                mel.x[set.cursor] = (int16_t)clampi(
                    mel.x[set.cursor] + e3 * 3, 10, 230);
                mel_derive();           /* resort; cursor follows its node */
                for (i = 0; i < mel.n; i++)
                    if (mel.tag[i] == tg) set.cursor = (uint8_t)i;
                lines_to_set();
                dirty = 1; t_change = fm1_ms;
            }
            if (e4 && set.cursor < mel.n) {
                int32_t t = (int32_t)mel.type[set.cursor] + (e4 > 0 ? 1 : 5);
                mel.type[set.cursor] = (uint8_t)(t % 6);
                mel_derive();
                lines_to_set();
                edit_preview();
                dirty = 1; t_change = fm1_ms;
            }
        } else {
            uint8_t *kp[4];
            int32_t ki;
            if (set.page == 0u) { kp[0] = &set.density; kp[1] = &set.wild; kp[2] = &set.mutstep; kp[3] = &set.bright; }
            else if (set.page == 1u) { kp[0] = &set.waveblend; kp[1] = &set.pwm; kp[2] = &set.fold; kp[3] = &set.tilt; }
            else if (set.page == 2u) { kp[0] = &set.filter; kp[1] = &set.decay; kp[2] = &set.noise; kp[3] = &set.bright; }
            else if (set.page == 3u) { kp[0] = 0; kp[1] = &set.arpamt; kp[2] = &set.echo; kp[3] = &set.swing; }
            else if (set.page == 4u) { kp[0] = &set.growrate; kp[1] = &set.prob; kp[2] = &set.octjump; kp[3] = &set.humanize; }
            else { kp[0] = &set.bub_density; kp[1] = &set.bub_mix; kp[2] = &set.bub_size; kp[3] = &set.bub_mode_val; }
            for (ki = 0; ki < 4; ki++) {
                if ((e = fm1_enc_take((uint32_t)(ENC_KNOB1 + ki))) != 0) {
                    if (set.page == 3u && ki == 0) {   /* GROOVE KNOB1 = tempo */
                        int32_t c = (int32_t)set.tempo + e * 2;
                        set.tempo = (uint8_t)(c < 50 ? 50 : c > 180 ? 180 : c);
                        clk_tempo = set.tempo;
                    } else {
                        int32_t c = (int32_t)*kp[ki] + e * 2;
                        int32_t hi = (set.page == 3u && ki == 3) ? 80 : 100;
                        *kp[ki] = (uint8_t)(c < 0 ? 0 : c > hi ? hi : c);
                    }
                    par_sync();
                    dirty = 1; t_change = fm1_ms;
                }
            }
        }
        if ((e = fm1_enc_take(ENC_SELECT)) != 0) {
            int32_t c = (int32_t)set.tempo + e;
            set.tempo = (uint8_t)(c < 50 ? 50 : c > 180 ? 180 : c);
            clk_tempo = set.tempo;
            dirty = 1; t_change = fm1_ms;
        }
        if ((e = fm1_enc_take(ENC_PRESETS)) != 0) {
            load_preset(set.preset + (e > 0 ? 1u : 7u));
            dirty = 1; t_change = fm1_ms;
        }
        if ((e = fm1_enc_take(ENC_ALGORITHM)) != 0) {
            algorithm_surprise();
            dirty = 1; t_change = fm1_ms;
        }

        word_poll();
        bubbles_poll();
        midi_poll(0);
        midi_apply_poll();
        if (midi_dirty_flag) { midi_dirty_flag = 0; dirty = 1; t_change = fm1_ms; }
        midi_queue_drain();

        if (bar_no != last_bar) {               /* ALGORITHM GROW per bar */
            last_bar = bar_no;
            if (grow_on && clk_run) {
                grow_step();
                dirty = 1; t_change = fm1_ms;
            }
        }
        if (preview_note && fm1_ms >= preview_until) {
            stop(preview_note);
            preview_note = 0;
        }

        if (clk_ui_beat != last_beat) {
            last_beat = clk_ui_beat;
            beat_ms = fm1_ms;
            last_beat_ms = beat_ms;
            beat_len_ms = 600000u / (clock_bpm10() ? clock_bpm10() : 1120u);
        }
        (void)beat_len_ms;

        fm1_led_key(BTN_PLAY, clk_run && (fm1_ms - beat_ms) > 90u);
        fm1_led_key(BTN_ENV, word_on || set.drums);
        fm1_led_key(BTN_SEL, grid_on || set.mode != 0u);
        fm1_led_key(BTN_EDIT, edit_on || set.page != 0u);
        fm1_led_key(BTN_GLO, set.outmode != 0u);
        fm1_led_key(BTN_LFO, grow_on || fm1_ms < press_flash_until);
        fm1_led_key(BTN_FX, edit_on);
        fm1_led_key(BTN_OCT_DOWN, oct < 0);
        fm1_led_key(BTN_OCT_UP, oct > 0);
        for (k = 0; k < 27u; k++) {
            uint32_t lit = (k == set.curkey);
            uint32_t v;
            for (v = 0; v < NV; v++)
                if (voice[v].gate && voice[v].note == held[k] && held[k]) lit = 1;
            fm1_led_key(KEY_LED(k), (int)lit);
        }

        if (fm1_ms - last_draw >= 40u) {
            uint32_t hd, fd;
            last_draw = fm1_ms;
            idle_ok = 1;
            draw_stage();
            hd = mel.id | (uint32_t)set.mode << 14 | (uint32_t)set.curkey << 16 |
                 (uint32_t)set.scale << 21 | (uint32_t)edit_on << 23 |
                 (uint32_t)grow_on << 24 | (uint32_t)mel.n << 25 |
                 (fm1_ms < banner_until ? 0x100000u | banner_seq << 21 : 0u);
            hd ^= midi_seq * 40503u;
            hd ^= (uint32_t)(set.drift[0] + 64) * 97u ^
                  (uint32_t)(set.drift[1] + 64) * 193u ^
                  (uint32_t)set.cursor * 389u;
            hd ^= (uint32_t)word_on * 31337u ^ (uint32_t)set.word_len * 27183u ^
                  (uint32_t)word_playing * 16127u ^ (uint32_t)word_idx * 8191u ^
                  (uint32_t)set.bub_mode_val * 4099u ^ (uint32_t)set.page * 2053u;
            hd ^= (uint32_t)grid_on * 769u ^ (uint32_t)set.voice_family * 1543u ^
                  (uint32_t)set.voice_letter * 3079u ^
                  (uint32_t)set.grid_cursor * 6151u ^
                  (uint32_t)set.grid[set.grid_cursor] * 12289u ^
                  (uint32_t)set.grid_mute * 24593u;
            if (hd != head_drawn) { head_drawn = hd; draw_header(); }
            fd = set.tempo | (uint32_t)clk_run << 8 | (uint32_t)set.page << 9 |
                 (uint32_t)set.outmode << 11 | (uint32_t)set.mode << 13 |
                 (uint32_t)(set.oct + 2u) << 15 | (uint32_t)edit_on << 18;
            fd ^= (uint32_t)set.density * 2654435761u;
            fd ^= (uint32_t)set.wild * 40503u;
            fd ^= (uint32_t)set.mutstep * 97u;
            fd ^= (uint32_t)set.bright * 193u;
            fd ^= (uint32_t)set.waveblend * 389u;
            fd ^= (uint32_t)set.filter * 769u;
            fd ^= (uint32_t)set.decay * 1543u;
            fd ^= (uint32_t)set.noise * 3079u;
            fd ^= (uint32_t)set.arpamt * 6151u;
            fd ^= (uint32_t)set.echo * 12289u;
            fd ^= (uint32_t)set.swing * 24593u;
            fd ^= (uint32_t)set.growrate * 49157u;
            fd ^= (uint32_t)set.prob * 98317u;
            fd ^= (uint32_t)set.octjump * 196613u;
            fd ^= (uint32_t)set.humanize * 393241u;
            fd ^= (uint32_t)set.bub_density * 3145739u ^
                  (uint32_t)set.bub_mix * 6291469u ^
                  (uint32_t)set.bub_size * 12582917u ^
                  (uint32_t)set.bub_mode_val * 25165843u ^
                  (uint32_t)word_on * 50331653u ^ (uint32_t)set.word_len * 100663319u;
            fd ^= (uint32_t)set.pwm * 786433u ^ (uint32_t)set.fold * 1572869u ^
                  (uint32_t)set.tilt * 3145739u ^ (uint32_t)grid_on * 6291469u ^
                  (uint32_t)set.voice_family * 12582917u;
            fd ^= clock_bpm10() * 49157u ^ (uint32_t)clk_ext() * 98317u;
            if (fd != foot_drawn) { foot_drawn = fd; draw_footer(); }
            idle_ok = 0;
        }

        if (dirty && quiet() && !clk_run && fm1_ms - t_change > 2000u) {
            set_check();
            lines_to_set();
            settings_save(&set, sizeof set);
            dirty = 0;
        }
    }
}
