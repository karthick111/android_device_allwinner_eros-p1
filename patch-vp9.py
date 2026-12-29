#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0
"""Generate the X9 CedarX VP9 decoder without modifying the vendor dump."""

import hashlib
import sys
from pathlib import Path

STOCK = "bb39655dbf3ddcbb659d504efe7eb93e1930ade8eb21a2db41dd29fa8bbe6d63"
PATCHED = "009cb5e2f51535e6e6e6a5d0074fe95a1ac2ff7da23fd3937cf4b16758103c38"


def generate(source, output):
    if source.resolve() == output.resolve() or (output.exists() and source.samefile(output)):
        raise SystemExit("VP9 output must be separate from the vendor input")
    data = bytearray(source.read_bytes())
    digest = hashlib.sha256(data).hexdigest()
    if digest == STOCK:
        # VP9SyncAndOutput: Thumb MOVW/MOVT r1, 7980000 -> 3840 * 2160.
        # Preserve the conditional branch and the limit for larger frames.
        data[0xb106:0xb10e] = bytes.fromhex("49f20001 c0f27e01")
    if hashlib.sha256(data).hexdigest() != PATCHED:
        raise SystemExit("Unexpected X9 VP9 library (input SHA-256 " + digest + ")")
    output.write_bytes(data)


if __name__ == "__main__":
    generate(Path(sys.argv[1]), Path(sys.argv[2]))
