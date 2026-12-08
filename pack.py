#!/usr/bin/env python3
"""Append the .rfm1 custom sections (manifest, credits, licence) to the wasm module."""
import json, pathlib, sys

here = pathlib.Path(__file__).parent
wasm = pathlib.Path(sys.argv[1]).read_bytes()
out = pathlib.Path(sys.argv[2])

manifest = {
    "rfm1": 1,
    "abi": 6,
    "id": "bs_line_box",
    "name": "BS Line Box",
    "version": "0.4",
    "license": "GPL-3.0-only",
    "source_url": "https://github.com/enzyme69/bs-line-box",
    "authors": ["Blender Sushi", "Muse (Meta)"],
    "built_by": "clang wasm32 freestanding, fm1-linebox/rfm1/glue.c",
    "memory_mib": 8,
}
credits = (
    "BS Line Box by Blender Sushi: random line patterns that become\n"
    "synth patches, "
    "inspired by Gakken electronic boxes.\n"
    "Built on Dinghy by zvenson, which stands on Felucca by Leo Kuroshita\n"
    "(Hugelton Instruments) with SLOOP's platform. GPL-3.0-only; the source\n"
    "accompanies this file (fm1-linebox/rfm1/ and fm1-linebox/dinghy/).\n"
)
license_text = (here.parent / "dinghy/LICENSE").read_text()
if not license_text.startswith("GNU GENERAL PUBLIC LICENSE"):
    license_text = "GPL-3.0-only\n\n" + license_text

def leb(n):
    b = bytearray()
    while True:
        x = n & 0x7F
        n >>= 7
        if n:
            b.append(x | 0x80)
        else:
            b.append(x)
            return bytes(b)

def custom(name, payload):
    body = leb(len(name)) + name.encode() + payload
    return b"\x00" + leb(len(body)) + body

data = wasm
data += custom("rfm1", json.dumps(manifest).encode())
data += custom("rfm1.credits", credits.encode())
data += custom("rfm1.license.0", license_text.encode())
out.write_bytes(data)
print(f"wrote {out} ({len(data)} bytes, wasm {len(wasm)})")
