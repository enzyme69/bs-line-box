#!/bin/sh
# Build bs-line-box-0.4.rfm1: freestanding wasm32, no imports, fixed 8 MiB memory.
set -e
cd "$(dirname "$0")"
python3 transform.py

EXPORTS="rfm1_version rfm1_get rfm1_layout rfm1_alloc rfm1_free rfm1_options \
rfm1_boot_options rfm1_init rfm1_tick rfm1_frame rfm1_idle rfm1_audio rfm1_midi_in \
rfm1_midi_out_take rfm1_halted rfm1_shutdown rfm1_flash_stage rfm1_flash \
rfm1_flash_dirty rfm1_flash_sync rfm1_stats rfm1_ui_info fm1core_get"
EXP=""
for e in $EXPORTS; do EXP="$EXP -Wl,--export=$e"; done

# clang if present, else zig cc (pip install ziglang) -- same wasm32 freestanding build
if command -v clang >/dev/null 2>&1; then
  CC="clang --target=wasm32"
  FEAT="-Xclang -target-feature -Xclang -simd128 \
  -Xclang -target-feature -Xclang -atomics \
  -Xclang -target-feature -Xclang -reference-types \
  -Xclang -target-feature -Xclang -tail-call \
  -Xclang -target-feature -Xclang -exception-handling"
elif command -v zig >/dev/null 2>&1; then
  CC="zig cc -target wasm32-freestanding"
  FEAT=""
else
  ZIGPY=$(ls -d "$HOME"/.local/lib/python*/site-packages 2>/dev/null | head -1)
  CC="env PYTHONPATH=$ZIGPY python3 -m ziglang cc -target wasm32-freestanding"
  FEAT=""
fi
$CC -nostdlib -O2 -g0 -ffp-contract=off -fno-builtin \
  -Wall -Wextra -Wno-unused-function -Wno-unused-parameter \
  $FEAT \
  -I../dinghy/firmware/src -I../dinghy/firmware/gen -I../dinghy/firmware/hal \
  -Wl,--no-entry -Wl,--export-memory \
  -Wl,--initial-memory=8388608 -Wl,--max-memory=8388608 \
  -Wl,-z,stack-size=1048576 -Wl,--strip-all \
  $EXP \
  -o bs_line_box.wasm glue.c

python3 pack.py bs_line_box.wasm ../bs-line-box-0.4.rfm1
python3 check.py ../bs-line-box-0.4.rfm1
