#!/usr/bin/env python3
"""PE address helpers for the IW5 binaries: sections, VA<->offset, strings and xrefs.

Stdlib only. Reads one file; writes nothing.

Usage:
    python3 pe_map.py sections <file>
    python3 pe_map.py string  <file> <text>          # print VA(s) of an ASCII string
    python3 pe_map.py xrefs   <file> <va>            # print code references to a VA
    python3 pe_map.py calls   <file> <va>            # print direct call/jmp sites to a VA
    python3 pe_map.py dump    <file> <va> <n>        # hex+ascii dump of the mapped bytes
"""

from __future__ import annotations

import re
import struct
import sys
from pathlib import Path


class PE:
    def __init__(self, path: Path):
        self.data = path.read_bytes()
        self.path = path
        e_lfanew = struct.unpack_from("<I", self.data, 0x3C)[0]
        if self.data[e_lfanew:e_lfanew + 4] != b"PE\0\0":
            raise ValueError(f"{path}: not a PE file")
        self.pe = e_lfanew
        self.n_sections = struct.unpack_from("<H", self.data, e_lfanew + 6)[0]
        self.optional_size = struct.unpack_from("<H", self.data, e_lfanew + 20)[0]
        self.image_base = struct.unpack_from("<I", self.data, e_lfanew + 24 + 28)[0]
        self.size_of_image = struct.unpack_from("<I", self.data, e_lfanew + 24 + 56)[0]
        self.sections = []
        offset = e_lfanew + 24 + self.optional_size
        for _ in range(self.n_sections):
            name = self.data[offset:offset + 8].rstrip(b"\0").decode("ascii", "replace")
            vsize, vaddr, raw_size, raw_ptr = struct.unpack_from("<IIII", self.data, offset + 8)
            chars = struct.unpack_from("<I", self.data, offset + 36)[0]
            self.sections.append({
                "name": name, "vsize": vsize, "vaddr": vaddr,
                "raw_size": raw_size, "raw_ptr": raw_ptr, "chars": chars,
            })
            offset += 40

    def section(self, name: str) -> dict:
        for s in self.sections:
            if s["name"].lower() == name.lower():
                return s
        raise KeyError(name)

    def va_to_offset(self, va: int) -> int:
        rva = va - self.image_base
        for s in self.sections:
            if s["vaddr"] <= rva < s["vaddr"] + max(s["vsize"], s["raw_size"]):
                return s["raw_ptr"] + (rva - s["vaddr"])
        raise ValueError(f"VA 0x{va:x} is not mapped")

    def offset_to_va(self, offset: int) -> int:
        for s in self.sections:
            if s["raw_ptr"] <= offset < s["raw_ptr"] + s["raw_size"]:
                return self.image_base + s["vaddr"] + (offset - s["raw_ptr"])
        raise ValueError(f"offset 0x{offset:x} is not in a section")

    def code_ranges(self):
        for s in self.sections:
            if s["chars"] & 0x20000000:  # IMAGE_SCN_MEM_EXECUTE
                yield s["raw_ptr"], s["raw_ptr"] + s["raw_size"], s

    def find_string(self, text: str) -> list[int]:
        needle = text.encode("ascii")
        hits = []
        start = 0
        while True:
            pos = self.data.find(needle, start)
            if pos < 0:
                return hits
            try:
                hits.append(self.offset_to_va(pos))
            except ValueError:
                pass
            start = pos + 1

    def xrefs(self, va: int) -> list[int]:
        """All code addresses holding the 4-byte little-endian VA."""
        needle = struct.pack("<I", va)
        hits = []
        for raw_ptr, raw_end, section in self.code_ranges():
            start = raw_ptr
            while True:
                pos = self.data.find(needle, start, raw_end)
                if pos < 0:
                    break
                hits.append(self.offset_to_va(pos))
                start = pos + 1
        return hits

    def direct_calls(self, va: int) -> list[int]:
        """Direct near call/jmp targets equal to va (E8/E9 rel32)."""
        hits = []
        for raw_ptr, raw_end, _ in self.code_ranges():
            pos = raw_ptr
            while pos < raw_end - 5:
                opcode = self.data[pos]
                if opcode in (0xE8, 0xE9):
                    rel = struct.unpack_from("<i", self.data, pos + 1)[0]
                    site_va = self.offset_to_va(pos)
                    if site_va + 5 + rel == va:
                        hits.append(site_va)
                pos += 1
        return hits


def hexdump(pe: PE, va: int, length: int) -> str:
    off = pe.va_to_offset(va)
    chunk = pe.data[off:off + length]
    lines = []
    for i in range(0, len(chunk), 16):
        row = chunk[i:i + 16]
        hexpart = " ".join(f"{b:02x}" for b in row)
        text = "".join(chr(b) if 32 <= b < 127 else "." for b in row)
        lines.append(f"  0x{va + i:08x}  {hexpart:<47}  {text}")
    return "\n".join(lines)


def main() -> int:
    if "--help" in sys.argv or "-h" in sys.argv:
        print(__doc__)
        return 0
    if len(sys.argv) < 3:
        print(__doc__)
        return 2
    command = sys.argv[1]
    pe = PE(Path(sys.argv[2]))

    if command == "sections":
        print(f"{pe.path.name}: image_base=0x{pe.image_base:x} size_of_image=0x{pe.size_of_image:x} "
              f"sections={pe.n_sections}")
        for s in pe.sections:
            flags = "".join([
                "R" if s["chars"] & 0x40000000 else "-",
                "W" if s["chars"] & 0x80000000 else "-",
                "X" if s["chars"] & 0x20000000 else "-",
            ])
            print(f"  {s['name']:<10} vaddr=0x{s['vaddr']:08x} vsize=0x{s['vsize']:08x} "
                  f"raw=0x{s['raw_ptr']:08x} raw_size=0x{s['raw_size']:08x} {flags}")
        return 0

    if command == "string":
        text = sys.argv[3]
        hits = pe.find_string(text)
        if not hits:
            print(f"string {text!r}: not found")
            return 1
        for va in hits:
            print(f"0x{va:08x}")
        return 0

    if command == "xrefs":
        va = int(sys.argv[3], 0)
        for hit in pe.xrefs(va):
            print(f"0x{hit:08x}")
        return 0

    if command == "calls":
        va = int(sys.argv[3], 0)
        for hit in pe.direct_calls(va):
            print(f"0x{hit:08x}")
        return 0

    if command == "dump":
        va = int(sys.argv[3], 0)
        length = int(sys.argv[4], 16) if len(sys.argv) > 4 else 64
        print(hexdump(pe, va, length))
        return 0

    print(__doc__)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
