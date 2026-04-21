#!/usr/bin/env python3
"""
Generate data/gb2312_utf8.bin: a 128KB blob that maps each BMP Unicode
codepoint (0..0xFFFF) to its GB2312 double-byte (hi, lo) pair, or (0, 0)
if the codepoint is not in GB2312.

The blob is indexed as `codepoint * 2`. First byte = GB2312 hi, second = lo.

Run once; commit the resulting data/gb2312_utf8.bin to the repo or re-run
before every `pio run -t uploadfs`.
"""
import os
import sys

OUT = os.path.join(os.path.dirname(__file__), "..", "data", "gb2312_utf8.bin")

def main() -> int:
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    table = bytearray(0x10000 * 2)
    mapped = 0
    for hi in range(0xA1, 0xFA):
        for lo in range(0xA1, 0xFF):
            raw = bytes([hi, lo])
            try:
                ch = raw.decode("gb2312")
            except UnicodeDecodeError:
                continue
            if len(ch) != 1:
                continue
            cp = ord(ch)
            if cp > 0xFFFF:
                continue
            table[cp * 2] = hi
            table[cp * 2 + 1] = lo
            mapped += 1
    with open(OUT, "wb") as f:
        f.write(table)
    print(f"wrote {OUT}: {len(table)} bytes, {mapped} codepoints mapped")
    return 0

if __name__ == "__main__":
    sys.exit(main())
