#!/usr/bin/env python3
"""Check a .rfm1 file against the format spec (our own checker; the official
rfm1_check.py is FM1VST code, which we do not run).

Verifies: magic, the rfm1 manifest (required fields, id shape), credits/licence
sections, imports (only the spec's WASI list; we expect none), the required
exports, and the memory (one, exported, fixed size, at most 32 MiB).
Instruction-level feature scanning is left to wasm-validate + the build flags.
"""
import json, pathlib, re, sys

data = pathlib.Path(sys.argv[1]).read_bytes()
assert data[:4] == b"\0asm" and data[4:8] == b"\x01\0\0\0", "not a wasm v1 module"

def leb(pos):
    n = shift = 0
    while True:
        b = data[pos]; pos += 1
        n |= (b & 0x7F) << shift; shift += 7
        if not b & 0x80:
            return n, pos

def name(pos):
    n, pos = leb(pos)
    return data[pos:pos + n].decode(), pos + n

sections, imports, exports, memories = [], [], [], []
pos = 8
while pos < len(data):
    sid = data[pos]; pos += 1
    size, pos = leb(pos)
    end = pos + size
    if sid == 0:
        nm, p = name(pos)
        sections.append((nm, data[p:end]))
    elif sid == 2:  # imports
        count, p = leb(pos)
        for _ in range(count):
            mod, p = name(p); nm, p = name(p)
            kind = data[p]; p += 1
            imports.append((mod, nm, kind))
            if kind == 0: _, p = leb(p)
            elif kind == 1: p += 1; _, p = leb(p); _, p = leb(p)
            elif kind == 2:
                flags, p = leb(p); _, p = leb(p)
                if flags & 1: _, p = leb(p)
            elif kind == 3: p += 2
    elif sid == 3:
        pass
    elif sid == 5:  # memories
        count, p = leb(pos)
        for _ in range(count):
            flags, p = leb(p)
            lo, p = leb(p)
            hi = None
            if flags & 1: hi, p = leb(p)
            memories.append((lo, hi))
    elif sid == 7:  # exports
        count, p = leb(pos)
        for _ in range(count):
            nm, p = name(p)
            kind = data[p]; p += 1
            _, p = leb(p)
            exports.append((nm, kind))
    pos = end

manifest = None
for nm, payload in sections:
    if nm == "rfm1":
        manifest = json.loads(payload)
assert manifest, "no rfm1 manifest section"
for f in ("rfm1", "abi", "id", "name", "version", "license", "source_url"):
    assert f in manifest, f"manifest missing {f}"
assert manifest["rfm1"] == 1 and manifest["abi"] == 6
assert re.fullmatch(r"[a-z0-9_]{1,31}", manifest["id"]), "bad id"
print("manifest:", json.dumps(manifest))
print("custom sections:", [nm for nm, _ in sections])
assert any(nm == "rfm1.credits" for nm, _ in sections), "no credits"
assert any(nm.startswith("rfm1.license.") for nm, _ in sections), "no licence text"

allowed = {("wasi_snapshot_preview1", n) for n in
           ("fd_write", "fd_read", "fd_close", "fd_seek", "clock_time_get", "proc_exit")}
bad = [(m, n) for m, n, _ in imports if (m, n) not in allowed]
assert not bad, f"disallowed imports: {bad}"
print("imports:", imports or "none")

required = ["memory", "rfm1_version", "rfm1_get", "rfm1_layout", "rfm1_alloc", "rfm1_free",
            "rfm1_options", "rfm1_boot_options", "rfm1_init", "rfm1_tick", "rfm1_frame",
            "rfm1_idle", "rfm1_audio", "rfm1_midi_in", "rfm1_midi_out_take", "rfm1_halted",
            "rfm1_shutdown", "rfm1_flash_stage", "rfm1_flash", "rfm1_flash_dirty",
            "rfm1_flash_sync", "rfm1_stats", "rfm1_ui_info"]
have = {nm for nm, _ in exports}
missing = [r for r in required if r not in have]
assert not missing, f"missing exports: {missing}"
print("exports ok:", len(exports))

assert len(memories) == 1, f"memories: {memories}"
lo, hi = memories[0]
assert hi == lo, f"memory not fixed: initial {lo} max {hi}"
assert lo * 65536 <= 32 * 1024 * 1024, "memory over 32 MiB"
print(f"memory: fixed {lo * 65536 // (1024*1024)} MiB")
print("CHECK OK")
