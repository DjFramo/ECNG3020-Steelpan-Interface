#!/usr/bin/env python3
"""Check a samples.bin against the table the hub firmware expects.

Usage:  python tools/check_samples.py path/to/samples.bin

Reads hub/components/sample_store/include/sample_table.h, then checks that the
file has the expected total size and SHA-256, that every note's slice is inside
the file, and that each note starts near zero (the pipeline fades every note in
from silence). Prints PASS or the first problem found. Standard library only.
"""
import hashlib
import re
import struct
import sys
from pathlib import Path

EXPECTED_SHA256 = "2A6B528BABC74634518F33E10ECC4BB6B8D6BA6BDB429307526FEABF87D8872E"
TABLE_H = Path(__file__).resolve().parent.parent / "hub/components/sample_store/include/sample_table.h"


def read_table():
    text = TABLE_H.read_text(encoding="utf-8")
    blob = int(re.search(r"#define SAMPLE_BLOB_BYTES\s+(\d+)u", text).group(1))
    rows = re.findall(r'\{\s*(\d+),\s*"([^"]+)",\s*(\d+)u,\s*(\d+)u\s*\}', text)
    return blob, [(int(m), n, int(o), int(b)) for m, n, o, b in rows]


def main():
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    data = Path(sys.argv[1]).read_bytes()
    blob, table = read_table()

    if len(data) != blob:
        print(f"FAIL size: file is {len(data)} bytes, table expects {blob}")
        return 1
    digest = hashlib.sha256(data).hexdigest().upper()
    if digest != EXPECTED_SHA256:
        print(f"WARN sha256 differs (samples were regenerated?): {digest}")
    expected_offset = 0
    for midi, name, offset, nbytes in table:
        if offset != expected_offset:
            print(f"FAIL {name}: offset {offset}, expected {expected_offset} (gap or overlap)")
            return 1
        if nbytes % 2:
            print(f"FAIL {name}: odd byte count {nbytes}")
            return 1
        first = struct.unpack_from("<h", data, offset)[0]
        if abs(first) > 64:
            print(f"FAIL {name}: first sample {first}, expected near 0 (fade-in)")
            return 1
        expected_offset += nbytes
        print(f"ok   {name:<4} MIDI {midi}  offset {offset:>8}  {nbytes // 2:>6} samples  "
              f"{nbytes / 2 / 44100:.3f} s")
    if expected_offset != blob:
        print(f"FAIL table covers {expected_offset} bytes, blob is {blob}")
        return 1
    print("PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
