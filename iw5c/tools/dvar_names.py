#!/usr/bin/env python3
"""Dump the dvar name pool of an IW5 engine image.

The engine keeps its dvar names in a table of 32-bit pointers to strings. This tool finds the
table and prints the names, which is how the dvar inventory in the evidence ledger was produced.

Stdlib only. Reads one file; writes nothing.

Usage:
    python3 dvar_names.py <file.exe> [--grep TEXT] [--json]
"""

from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pe_map import PE  # noqa: E402

# The pool holds pointers into the read-only data section.
DATA_RANGES = ((0x0A18F000, 0x0A2DE000),)  # .clr of the supplied build, image base 0x400000


def looks_like_name(pe: PE, address: int) -> str | None:
    try:
        offset = pe.va_to_offset(address)
    except ValueError:
        return None

    end = pe.data.find(b"\0", offset, offset + 128)
    if end < 0:
        return None

    raw = pe.data[offset:end]
    if not raw or len(raw) > 64:
        return None
    if not all(32 <= b < 127 for b in raw):
        return None

    name = raw.decode("ascii")
    if not name[0].isalpha():
        return None
    return name


def find_pool(pe: PE) -> list[str]:
    # The table is a run of pointers to consecutive strings; find the longest such run.
    best: list[str] = []

    for section in pe.sections:
        if section["chars"] & 0x20000000:  # executable
            continue

        start = section["raw_ptr"]
        end = start + section["raw_size"]
        run: list[str] = []

        for offset in range(start, end - 4, 4):
            address = struct.unpack_from("<I", pe.data, offset)[0]
            name = looks_like_name(pe, address)
            if name is None:
                if len(run) > len(best):
                    best = run
                run = []
                continue
            run.append(name)

        if len(run) > len(best):
            best = run

    return best


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    if "--help" in sys.argv or "-h" in sys.argv:
        print(__doc__)
        return 0

    path = Path(sys.argv[1])
    pe = PE(path)
    names = find_pool(pe)

    if not names:
        print(f"{path.name}: no dvar name pool found")
        return 1

    grep = None
    if "--grep" in sys.argv:
        grep = sys.argv[sys.argv.index("--grep") + 1].lower()

    if "--json" in sys.argv:
        print(json.dumps(names, indent=2))
        return 0

    print(f"{path.name}: {len(names)} dvar names")
    for name in names:
        if grep and grep not in name.lower():
            continue
        print(f"  {name}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
