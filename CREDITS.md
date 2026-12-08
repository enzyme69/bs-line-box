# Credits and third-party notes

## BS Line Box

- **Concept and design:** Blender Sushi
- **Built with:** Muse (Meta), from Blender Sushi's design direction
- **Licence:** GPL-3.0-only (see [LICENSE](LICENSE)). The complete
  corresponding source is in this repository: `rfm1/` (RemoteFM1 build)
  and `dinghy/` (flashable build base and app wiring). Anyone sharing
  BS Line Box, modified or not, must share that source under the same
  licence.

## Base platform — Dinghy / Felucca lineage (GPL-3.0-only)

BS Line Box is built on **Dinghy** by zvenson, which stands on
**Felucca** by Leo Kuroshita (Hügelton Instruments) with SLOOP's
platform. The full who-made-what table ships with the source in
`dinghy/LICENSING.md`; in summary:

| Part | Credit |
|---|---|
| Platform (`firmware/hal/`, `firmware/loader/`, `crt0.S`, `app.ld`, much of `firmware/src/`, `tools/`) | Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments ([Felucca](https://github.com/hugelton/Felucca)), with the changes of [SLOOP](https://github.com/isod89/sloop-fm1) (isod89) |
| SMK-37 board layer (parts of `hal/`, `lcd.c`, `ota.c`, `bootguard.h`, `firmware/loader/`, packaging tools, related tests) | Copyright (C) 2026 M. Geisler (genkigenki/makkuro), from [genkigenki/sloop-fm1](https://github.com/genkigenki/sloop-fm1) branch `smk37` |
| TRS MIDI IN (`firmware/src/midi_uart.c`) | Felucca's, as sloopDX carries it; ring read by content from Felucca [Salt] 0.9-salt14 by ChanceTheMaker (found by keremimo) |
| Update loader screen (`firmware/loader/ldr_screen.c`, tests) | Copyright (C) 2026 zvenson (from OberVave); idea, 5×7 letters and layout from [Skiff](https://github.com/illuminus5/skiff) by illuminus5, GPL-3.0 |
| Storage, LCD idle handling, SMK-37 wiring, pad queue, CI (from OberVave) | Copyright (C) 2026 zvenson |
| MIDI clock lock, MIDI basics, backup, link and mirror kit headers (from OberVave 0.6) | Copyright (C) 2026 zvenson; backup asked for by dmochen |
| Dinghy app scaffold, platform wiring, host-mode tests, docs | zvenson |

## Third-party material in the base

| What | Licence | Where |
|---|---|---|
| Screen mirror (`dinghy/firmware/src/screen_mirror/`), Copyright (c) 2026 Patrick F. Kellogg, for [FM-1 Mirror](https://github.com/pfkellogg/fm1-mirror) | MIT | `dinghy/firmware/src/screen_mirror/LICENSE` |
| Terminus font 8×16 (ter-u16n), rendered into `dinghy/firmware/gen/felucca_font.h` | SIL OFL 1.1 | `dinghy/assets/fonts/Terminus-LICENSE.txt` |
| JieLi AC79 SDK files (`uboot.boot`, `cfg_tool.bin`, `eq_cfg_hw.bin`) are read from the builder's SDK checkout at build time and placed in the `.fwsc` package; no SDK files are in this source tree | Apache-2.0 | <https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK> |

## Logos and trademarks

- The Dinghy logo (`dinghy/assets/logo.svg` / `logo.png`) carries the
  designburg signet: Copyright (C) designburg, all rights reserved,
  **not** under the GPL. It marks Dinghy itself; BS Line Box does not
  use it as its own logo.
- "Felucca" and "Hügelton Instruments" are names of Hügelton
  Instruments. "M-VAVE", "FM-1", "SMK-37" and "MKE-P37" belong to their
  owners. "Gakken" belongs to its owner; BS Line Box is merely inspired
  by Gakken electronic boxes. RemoteFM1 is by Quixotic7; Koala Sampler
  belongs to its maker. BS Line Box is not made or endorsed by any of
  them.

## Screenshots

The screenshots in `assets/` were rendered by the firmware's own host
harness and are part of this GPL-3.0 release.
