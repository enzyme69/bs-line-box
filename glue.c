/* SPDX-License-Identifier: GPL-3.0-only */
/* BS Line Box for RemoteFM1 (.rfm1): Gakken electronic-box random line patterns as synth patches.
 *
 * One translation unit, freestanding wasm32 (no libc, no imports):
 *   - the fm1core ABI 6 panel/descriptor layouts, written from the .rfm1 format spec
 *     (RemoteFM1IOS docs/RFM1-FORMAT.md sections 2 and 5);
 *   - a Dinghy-platform stub (panel in, LEDs/LCD out, storage in a flash image, MIDI queues)
 *     standing where tests/host.c stands in Dinghy's host mode;
 *   - Dinghy's gfx.c and the line box app itself (linebox_app.c, generated from the flashable
 *     firmware's dinghy.c by transform.py; app_main split into app_init + app_step);
 *   - the descriptor and the rfm1_* exports.
 *
 * Built on Dinghy by zvenson, which stands on Felucca by Leo Kuroshita (Hügelton
 * Instruments) with SLOOP's platform. GPL-3.0-only; source accompanies the .rfm1.
 */
#include <stdint.h>
#include <stddef.h>

/* ---- mini libc (the compiler emits calls to these; the app itself is freestanding) ---- */
void *memcpy(void *d, const void *s, size_t n)
{
    uint8_t *dd = d;
    const uint8_t *ss = s;
    while (n--) *dd++ = *ss++;
    return d;
}
void *memmove(void *d, const void *s, size_t n)
{
    uint8_t *dd = d;
    const uint8_t *ss = s;
    if (dd < ss) while (n--) *dd++ = *ss++;
    else { dd += n; ss += n; while (n--) *--dd = *--ss; }
    return d;
}
void *memset(void *d, int c, size_t n)
{
    uint8_t *dd = d;
    while (n--) *dd++ = (uint8_t)c;
    return d;
}
int memcmp(const void *a, const void *b, size_t n)
{
    const uint8_t *aa = a, *bb = b;
    while (n--) { if (*aa != *bb) return *aa - *bb; aa++; bb++; }
    return 0;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }

/* ---- the fm1core ABI (version 6) panel and descriptor layouts ---- */
#define P_LCD_W 240
#define P_LCD_H 240
#define P_NKEY 27
#define P_NBTN 14
#define P_NENC 7
#define P_NCOL 11
#define P_NLINE 4
#define P_NB 14
#define P_NE 8
enum { P_LED_OFF = 0, P_LED_FAINT = 12, P_LED_DIM = 40, P_LED_MID = 96, P_LED_LIT = 255 };

typedef struct {
    volatile uint32_t keys, buttons;
    volatile uint32_t keys_tap, buttons_tap;
    volatile int32_t enc[P_NENC];
    volatile int32_t master;
    volatile uint8_t key_vel[P_NKEY];
    volatile uint8_t key_lean[P_NKEY];
    uint8_t led[P_NCOL][P_NLINE];
    uint8_t led_play_green;
    uint16_t lcd[P_LCD_W * P_LCD_H];
    volatile uint32_t lcd_writes;
    uint8_t btn_id[P_NB];
    uint8_t enc_id[P_NE - 1];
    int8_t enc_dir[P_NE - 1];
    uint8_t ready;
} panel_t;

typedef struct {
    const char *name;
    int32_t min, max, def;
    const char *const *names;
    const char *unit;
    int32_t (*get)(void);
    void (*set)(int32_t v);
    void (*text)(int32_t v, char *buf, uint32_t n);
    int32_t (*target)(void);
    uint32_t flags;
    const char *path;
} param_t;

typedef struct {
    uint32_t abi_version;
    const char *id, *name, *version, *source_url;
    const char *family, *license, *gated;
    uint32_t flash_size;
    const char *button_names[P_NB];
    const param_t *params;
    uint32_t nparams;
    panel_t *panel;
    const int8_t *keymap;
    void (*options)(const char *flash_path, int no_flash, int save_on_exit, int headless);
    int (*boot_options)(int fail, const char *reason, int stage);
    void (*init)(int demo);
    void (*tick)(uint32_t ms);
    void (*frame)(void);
    void (*idle)(void);
    void (*audio)(int16_t *stereo, uint32_t frames);
    int (*midi_in)(uint32_t pkt);
    int (*midi_out_take)(uint32_t *pkt);
    void (*dump)(void);
    void (*stats)(uint32_t *shed, uint32_t *cpu_pct);
    void (*ui_info)(char *buf, uint32_t n);
    void (*shutdown)(void);
    int (*halted)(void);
    int (*flash_stage)(const uint8_t *bytes, uint32_t n);
    uint8_t *(*flash)(void);
    uint32_t (*flash_dirty)(void);
    int (*flash_sync)(void);
    uint32_t (*param_epoch)(void);
    int32_t (*knob_target)(int role);
    const char *credits;
} core_t;

static panel_t panel;
/* key id at (row, column): Dinghy hal/fm1_input.h FM1_KEYMAP, the factory wiring */
static const int8_t KEYMAP[6][P_NCOL] = {
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    { 5, 11,  4, 10,  3,  9,  2,  8, -1, -1, -1},
    {34, 35, 36, 37, 38, 40, 39, 13,  7,  6, 12},
    {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33},
    { 0,  1, 15, 14, 17, 16, 19, 18, 20, 21, 22},
    {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
};

/* ---- the Dinghy platform stub ---- */
enum { BTN_OCT_DOWN = 0, BTN_OCT_UP, BTN_FX, BTN_SEL, BTN_ENV, BTN_LFO, BTN_EDIT, BTN_GLO,
       BTN_HOME, BTN_SAVE, BTN_ARP, BTN_SEQ, BTN_PLAY, BTN_REC };
enum { ENC_SELECT = 0, ENC_ALGORITHM, ENC_KNOB1, ENC_KNOB2, ENC_KNOB3, ENC_KNOB4, ENC_PRESETS };
#define KEY_LED(k) (14u + (k))

static volatile uint32_t fm1_ms;
static struct { uint32_t notes, buttons; } fm1_in;
static uint32_t edge_down, edge_up, edge_up_next;
static uint32_t fm1_input_edges(uint32_t *released)
{
    uint32_t b = edge_down;
    edge_down = 0;
    *released = edge_up;
    edge_up = edge_up_next;
    edge_up_next = 0;
    return b;
}
static uint32_t fm1_input_note_edges(void) { return 0; }
static int32_t enc_owed[P_NENC];
static int32_t fm1_enc_take(uint32_t e)
{
    int32_t v = enc_owed[e % P_NENC];
    enc_owed[e % P_NENC] = 0;
    return v;
}
static void platform_poll(void) {}   /* time and input arrive in tick(), before app_step() */

/* LEDs: level per id (0..13 buttons, 14..40 keys), placed through the keymap in frame/idle */
static uint8_t led_level[41];
static void fm1_led_key(uint32_t id, int on) { if (id < 41u) led_level[id] = on ? P_LED_LIT : P_LED_OFF; }
static void fm1_led_key_glow(uint32_t id, int on)
{
    if (id < 41u && led_level[id] != P_LED_LIT) led_level[id] = on ? P_LED_DIM : P_LED_OFF;
}

/* screen: native RGB565 framebuffer, byte-swapped into the panel on frame/idle when changed */
static uint16_t fb[P_LCD_W * P_LCD_H];
static uint16_t fb_seen[P_LCD_W * P_LCD_H];
static void lcd_sync(void) {}
static void lcd_fill(uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint16_t c)
{
    uint32_t i, j;
    for (j = y; j < y + h && j < 240u; j++)
        for (i = x; i < x + w && i < 240u; i++)
            fb[j * 240u + i] = c;
}
static void lcd_blit(uint32_t x, uint32_t y, uint32_t w, uint32_t h, const uint16_t *px)
{
    uint32_t i, j;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (x + i < 240u && y + j < 240u) {
                uint16_t c = px[j * w + i];
                fb[(y + j) * 240u + x + i] = (uint16_t)(c >> 8 | c << 8);
            }
}
#define CV_MAX (240u * 192u)
#include "../dinghy/firmware/src/gfx.c"

/* storage: settings/blobs/slots inside the flash image at the device's own offsets
 * (dinghy store.h), host.c's record format: [used][length 24-bit LE][bytes] */
#define FLASH_SIZE 0x100000u
#define SETTINGS_AT 0xFC000u
#define BLOBS_AT 0xF4000u
#define SLOTS_AT 0x97000u
#define NBLOB 8u
#define NSLOT 8u
#define SECTOR_MAX (4096u - 12u)
#define SLOT_MAX (4u * 4096u - 12u)
static uint8_t flash_img[FLASH_SIZE];
static uint32_t flash_dirty_n;
static int store_load(uint32_t at, uint32_t max, void *p, uint32_t n)
{
    const uint8_t *a = flash_img + at;
    if (a[0] != 1u || n > max || (uint32_t)(a[1] | a[2] << 8 | a[3] << 16) != n) return -1;
    memcpy(p, a + 4, n);
    return 0;
}
static int store_save(uint32_t at, uint32_t max, const void *p, uint32_t n)
{
    uint8_t *a = flash_img + at;
    if (n > max) return -1;
    a[0] = 1;
    a[1] = (uint8_t)n;
    a[2] = (uint8_t)(n >> 8);
    a[3] = (uint8_t)(n >> 16);
    memcpy(a + 4, p, n);
    flash_dirty_n++;
    return 0;
}
static int settings_load(void *p, uint32_t n) { return store_load(SETTINGS_AT, SECTOR_MAX, p, n); }
static int settings_save(const void *p, uint32_t n) { return store_save(SETTINGS_AT, SECTOR_MAX, p, n); }
static int blob_load(uint32_t i, void *p, uint32_t n)
{ return i < NBLOB ? store_load(BLOBS_AT + i * 0x1000u, SECTOR_MAX, p, n) : -1; }
static int blob_save(uint32_t i, const void *p, uint32_t n)
{ return i < NBLOB ? store_save(BLOBS_AT + i * 0x1000u, SECTOR_MAX, p, n) : -1; }
static int slot_load(uint32_t i, void *p, uint32_t n)
{ return i < NSLOT ? store_load(SLOTS_AT + i * 0x4000u, SLOT_MAX, p, n) : -1; }
static int slot_save(uint32_t i, const void *p, uint32_t n)
{ return i < NSLOT ? store_save(SLOTS_AT + i * 0x4000u, SLOT_MAX, p, n) : -1; }

/* MIDI queues: in (status, d1, d2, source), out (USB-MIDI packets) */
static uint8_t mq[64][4];
static uint32_t mq_w, mq_r;
static int midi_get(uint8_t *st, uint8_t *d1, uint8_t *d2)
{
    int src;
    if (mq_r == mq_w) return 0;
    *st = mq[mq_r % 64u][0];
    *d1 = mq[mq_r % 64u][1];
    *d2 = mq[mq_r % 64u][2];
    src = mq[mq_r % 64u][3] ? mq[mq_r % 64u][3] : 1;
    mq_r++;
    return src;
}
static uint32_t mo[64], mo_w, mo_r;
static void midi_send(uint32_t st, uint32_t d1, uint32_t d2)
{
    uint32_t cin = st >= 0xF8u ? 0xFu : (st >> 4) & 0xFu;
    if (mo_w - mo_r >= 64u) return;
    mo[mo_w++ % 64u] = cin | (st & 0xFFu) << 8 | (d1 & 0x7Fu) << 16 | (d2 & 0x7Fu) << 24;
}

/* ---- the app ---- */
#define FS 44100u
#include "linebox_app.c"

/* ---- core entry points ---- */
static uint8_t booted;
static int32_t master_knob = 724 * 16, master_q12 = 2048;

static void push_out(void)
{
    uint32_t id, c, l, i;
    for (c = 0; c < P_NCOL; c++)
        for (l = 0; l < P_NLINE; l++) {
            int8_t k = KEYMAP[l + 1][c];
            panel.led[c][l] = k >= 0 ? led_level[(uint32_t)k] : P_LED_OFF;
        }
    panel.led_play_green = 0;   /* the app drives PLAY's red LED only */
    (void)id;
    if (memcmp(fb_seen, fb, sizeof fb)) {
        memcpy(fb_seen, fb, sizeof fb);
        for (i = 0; i < P_LCD_W * P_LCD_H; i++) {
            uint16_t v = fb[i];
            panel.lcd[i] = (uint16_t)(v >> 8 | v << 8);   /* RGB565 big-endian, as sent */
        }
        panel.lcd_writes++;
    }
}

static void core_options(const char *path, int no_flash, int save, int headless)
{ (void)path; (void)no_flash; (void)save; (void)headless; }

static void core_init(int demo)
{
    static const uint8_t BTN[P_NB] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 0, 1};
    static const uint8_t ENC[P_NE - 1] = {0, 1, 6, 2, 3, 4, 5};   /* SELECT ALGO PRESETS K1..K4 */
    uint32_t i;
    (void)demo;
    if (booted) return;
    booted = 1;
    for (i = 0; i < P_NB; i++) panel.btn_id[i] = BTN[i];
    for (i = 0; i < P_NE - 1; i++) { panel.enc_id[i] = ENC[i]; panel.enc_dir[i] = 1; }
    if (!panel.master) panel.master = 724;   /* the host gave none: the device's power-on level */
    master_knob = panel.master * 16;
    fm1_ms = 0;
    app_init();
    push_out();
}

static void core_tick(uint32_t ms)
{
    static uint32_t prev_held;
    uint32_t held, tap, i;
    int32_t a;
    if (!booted) return;
    fm1_ms = ms;
    held = panel.buttons & 0x3FFFu;
    tap = panel.buttons_tap & 0x3FFFu;
    panel.buttons_tap = 0;
    edge_down |= (held & ~prev_held) | tap;
    edge_up |= prev_held & ~held;
    edge_up_next |= tap & ~held;   /* a tap's release lands on the next pass */
    prev_held = held;
    fm1_in.buttons = held;
    fm1_in.notes = (panel.keys | panel.keys_tap) & ((1u << P_NKEY) - 1u);
    panel.keys_tap = 0;
    for (i = 0; i < P_NENC; i++) {
        enc_owed[i] += panel.enc[i];
        panel.enc[i] = 0;
    }
    a = panel.master;
    a = a < 0 ? 0 : a > 1023 ? 1023 : a;
    master_knob += (a * 16 - master_knob) / 8;         /* the device's IIR + curve */
    master_q12 = (int32_t)(((uint32_t)(master_knob / 16) * (uint32_t)(master_knob / 16)) >> 8);
    app_step();
}

static void core_frame(void) { if (booted) push_out(); }
static void core_idle(void) { if (booted) push_out(); }

static void core_audio(int16_t *stereo, uint32_t frames)
{
    static int32_t blk[2 * 256];
    while (frames) {
        uint32_t k = frames < 256u ? frames : 256u, i;
        memset(blk, 0, sizeof blk);
        if (booted) app_audio(blk, k);
        for (i = 0; i < 2u * k; i++) {
            int32_t v = (int32_t)(((int64_t)blk[i] * master_q12) >> 12);
            stereo[i] = (int16_t)(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
        }
        stereo += 2u * k;
        frames -= k;
    }
}

static int core_midi_in(uint32_t pkt)
{
    uint32_t cin = pkt & 0xFu, st = (pkt >> 8) & 0xFFu;
    if (st >= 0xF8u) { clock_rt(st); return 1; }       /* clock/transport, as they arrive */
    if (cin < 0x8u || st < 0x80u) return 1;            /* SysEx etc.: not the app's MIDI in */
    if (mq_w - mq_r >= 64u) return 0;
    mq[mq_w % 64u][0] = (uint8_t)st;
    mq[mq_w % 64u][1] = (uint8_t)((pkt >> 16) & 0x7Fu);
    mq[mq_w % 64u][2] = (uint8_t)((pkt >> 24) & 0x7Fu);
    mq[mq_w % 64u][3] = 1;
    mq_w++;
    return 1;
}
static int core_midi_out_take(uint32_t *pkt)
{
    if (mo_r == mo_w) return 0;
    *pkt = mo[mo_r++ % 64u];
    return 1;
}
static void core_dump(void) {}
static void core_stats(uint32_t *shed, uint32_t *cpu)
{
    if (shed) *shed = 0;
    if (cpu) *cpu = 0;
}
static void core_ui_info(char *buf, uint32_t n)
{
    const char *s = booted ? (clk_run ? "BS Line Box: playing" : "BS Line Box: stopped")
                           : "off";
    uint32_t i = 0;
    if (!buf || !n) return;
    while (s[i] && i + 1u < n) { buf[i] = s[i]; i++; }
    buf[i] = 0;
}
static int core_flash_sync(void)
{
    if (booted && app_dirty) {
        set_check();
        settings_save(&set, sizeof set);
        app_dirty = 0;
    }
    return 1;
}
static void core_shutdown(void) { core_flash_sync(); }
static int core_halted(void) { return 0; }
static int core_flash_stage(const uint8_t *bytes, uint32_t n)
{
    memset(flash_img, 0xFF, sizeof flash_img);
    if (bytes && n) memcpy(flash_img, bytes, n < FLASH_SIZE ? n : FLASH_SIZE);
    return 1;
}
static uint8_t *core_flash(void) { return flash_img; }
static uint32_t core_flash_dirty(void) { return flash_dirty_n; }

/* button_names below are in FM1P_B order: FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCTDN OCTUP */

static const core_t CORE = {
    .abi_version = 6,
    .id = "bs_line_box",
    .name = "BS Line Box",
    .version = "0.4",
    .source_url = "https://github.com/enzyme69/bs-line-box",
    .family = "dinghy",
    .license = "GPL-3.0-only",
    .gated = 0,
    .flash_size = FLASH_SIZE,
    .button_names = {"RE-ROLL", "SWITCH", "DRUMS", "WEIRD", "KNOBS", "OUT MODE", "RESET", "SAVE",
                     "PRESET-", "RECALL", "PLAY", "TAP", "OCT-", "OCT+"},
    .params = 0,
    .nparams = 0,
    .panel = &panel,
    .keymap = &KEYMAP[0][0],
    .options = core_options,
    .boot_options = 0,
    .init = core_init,
    .tick = core_tick,
    .frame = core_frame,
    .idle = core_idle,
    .audio = core_audio,
    .midi_in = core_midi_in,
    .midi_out_take = core_midi_out_take,
    .dump = core_dump,
    .stats = core_stats,
    .ui_info = core_ui_info,
    .shutdown = core_shutdown,
    .halted = core_halted,
    .flash_stage = core_flash_stage,
    .flash = core_flash,
    .flash_dirty = core_flash_dirty,
    .flash_sync = core_flash_sync,
    .param_epoch = 0,
    .knob_target = 0,
    .credits = "BS Line Box by Blender Sushi: random line patterns that become\n"
               "synth patches, "
               "inspired by Gakken electronic boxes.\n"
               "Built on Dinghy by zvenson, which stands on Felucca by Leo Kuroshita\n"
               "(Hugelton Instruments) with SLOOP's platform. GPL-3.0-only; the source\n"
               "accompanies this file (fm1-linebox/rfm1/ and fm1-linebox/dinghy/).",
};
const core_t *fm1core_get(uint32_t abi) { return abi == 6u ? &CORE : 0; }

/* ---- the .rfm1 exports (format spec section 2) ---- */
int32_t rfm1_version(void) { return 1; }
const core_t *rfm1_get(uint32_t abi) { return fm1core_get(abi); }
int32_t rfm1_layout(int32_t i)
{
    static const int32_t L[] = {
        (int32_t)sizeof(panel_t),
        (int32_t)offsetof(panel_t, keys), (int32_t)offsetof(panel_t, buttons),
        (int32_t)offsetof(panel_t, keys_tap), (int32_t)offsetof(panel_t, buttons_tap),
        (int32_t)offsetof(panel_t, enc), (int32_t)offsetof(panel_t, master),
        (int32_t)offsetof(panel_t, key_vel), (int32_t)offsetof(panel_t, key_lean),
        (int32_t)offsetof(panel_t, led), (int32_t)offsetof(panel_t, led_play_green),
        (int32_t)offsetof(panel_t, lcd), (int32_t)offsetof(panel_t, lcd_writes),
        (int32_t)offsetof(panel_t, btn_id), (int32_t)offsetof(panel_t, enc_id),
        (int32_t)offsetof(panel_t, enc_dir), (int32_t)offsetof(panel_t, ready),
        (int32_t)sizeof(core_t),
        (int32_t)offsetof(core_t, abi_version), (int32_t)offsetof(core_t, id),
        (int32_t)offsetof(core_t, name), (int32_t)offsetof(core_t, version),
        (int32_t)offsetof(core_t, source_url), (int32_t)offsetof(core_t, family),
        (int32_t)offsetof(core_t, license), (int32_t)offsetof(core_t, gated),
        (int32_t)offsetof(core_t, flash_size), (int32_t)offsetof(core_t, button_names),
        (int32_t)offsetof(core_t, params), (int32_t)offsetof(core_t, nparams),
        (int32_t)offsetof(core_t, panel), (int32_t)offsetof(core_t, keymap),
        (int32_t)offsetof(core_t, options), (int32_t)offsetof(core_t, credits),
    };
    return i >= 0 && i < (int32_t)(sizeof L / sizeof L[0]) ? L[i] : -1;
}
static uint8_t arena[2 * 1024 * 1024 + 128 * 1024];   /* hosts may alloc a whole flash image here */
static uint32_t arena_n;
void *rfm1_alloc(uint32_t n)
{
    uint32_t at = (arena_n + 7u) & ~7u;
    if (at + n > sizeof arena) return 0;
    arena_n = at + n;
    return arena + at;
}
void rfm1_free(void *p) { (void)p; }
void rfm1_options(const char *path, int32_t no_flash, int32_t save, int32_t headless)
{ core_options(path, no_flash, save, headless); }
int32_t rfm1_boot_options(int32_t fail, const char *reason, int32_t stage)
{ (void)fail; (void)reason; (void)stage; return 1; }   /* no boot guard */
void rfm1_init(int32_t demo) { core_init(demo); }
void rfm1_tick(uint32_t ms) { core_tick(ms); }
void rfm1_frame(void) { core_frame(); }
void rfm1_idle(void) { core_idle(); }
void rfm1_audio(int16_t *out, uint32_t frames) { core_audio(out, frames); }
int32_t rfm1_midi_in(uint32_t pkt) { return core_midi_in(pkt); }
int32_t rfm1_midi_out_take(uint32_t *pkt) { return core_midi_out_take(pkt); }
int32_t rfm1_halted(void) { return core_halted(); }
void rfm1_shutdown(void) { core_shutdown(); }
int32_t rfm1_flash_stage(const uint8_t *bytes, uint32_t n) { return core_flash_stage(bytes, n); }
uint8_t *rfm1_flash(void) { return core_flash(); }
int32_t rfm1_flash_dirty(void) { return (int32_t)core_flash_dirty(); }
int32_t rfm1_flash_sync(void) { return core_flash_sync(); }
void rfm1_stats(uint32_t *shed, uint32_t *cpu) { core_stats(shed, cpu); }
void rfm1_ui_info(char *buf, uint32_t n) { core_ui_info(buf, n); }
