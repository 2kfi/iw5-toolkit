#!/usr/bin/env python3
"""Locate the IW5 master-server endpoint builder inside an IW5 engine image.

The client engine does not store the master endpoint as text. It stores two 16-byte blobs as
32-bit immediates and XORs them at runtime, then formats the result with "%s:%hu" and the port
literal 20810 (0x514a). This tool finds that code without hardcoding an address, so the same
algorithm can be used at runtime against whichever engine build is loaded.

Stdlib only. Reads one file; writes nothing.

Usage:
    python3 master_endpoint_scan.py <file.pe> [--json]
"""

from __future__ import annotations

import json
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from pe_map import PE  # noqa: E402

# movl $imm32, disp8(%ebp) -> c7 45 dd imm32
MOVL_EBP = 0xC745
# push $imm32 -> 68 imm32
PUSH_IMM = 0x68


def is_dotted_quad(text: str) -> bool:
    parts = text.split(".")
    if len(parts) != 4:
        return False
    return all(p.isdigit() and 0 <= int(p) <= 255 and (p == "0" or not p.startswith("0")) for p in parts)


def blob_bytes(immediates: list[int]) -> bytes:
    return b"".join(struct.pack("<I", value) for value in immediates)


def scan(pe: PE) -> list[dict]:
    """Return every master-endpoint builder found in the executable sections."""
    sites = []
    for raw_ptr, raw_end, section in pe.code_ranges():
        data = pe.data[raw_ptr:raw_end]
        movl_sites = []
        for i in range(len(data) - 6):
            if data[i] == 0xC7 and data[i + 1] == MOVL_EBP & 0xFF:
                movl_sites.append((i, struct.unpack_from("<I", data, i + 3)[0]))

        for index in range(len(movl_sites) - 7):
            window = movl_sites[index:index + 8]
            offsets = [w[0] for w in window]
            immediates = [w[1] for w in window]
            # The eight immediates must be close together: they are written into two stack
            # slots that are then copied and XORed.
            if offsets[-1] - offsets[0] > 128:
                continue

            a = blob_bytes(immediates[:4])
            b = blob_bytes(immediates[4:])
            xored = bytes(x ^ y for x, y in zip(a, b))
            if not xored.endswith(b"\0"):
                continue
            try:
                ip = xored[:-1].decode("ascii")
            except UnicodeDecodeError:
                continue
            if not is_dotted_quad(ip):
                continue

            # The port is pushed after the blobs and before the "%s:%hu" format string.
            port_offset = None
            port = None
            format_va = None
            for i in range(offsets[-1] + 6, min(offsets[-1] + 128, len(data) - 5)):
                if data[i] != PUSH_IMM:
                    continue
                value = struct.unpack_from("<I", data, i + 1)[0]
                if port_offset is None and 1 <= value <= 65535:
                    port_offset = i + 1
                    port = value
                elif port_offset is not None:
                    format_va = value
                    break

            if port_offset is None or format_va is None:
                continue

            format_text = None
            try:
                format_text = pe.data[pe.va_to_offset(format_va):pe.va_to_offset(format_va) + 16]
                format_text = format_text.split(b"\0")[0].decode("ascii")
            except ValueError:
                pass

            sites.append({
                "section": section["name"],
                "function_va": pe.offset_to_va(raw_ptr + offsets[0]),
                "blob_immediate_vas": [pe.offset_to_va(raw_ptr + o + 3) for o in offsets],
                "blob_immediates": [f"0x{v:08x}" for v in immediates],
                "current_ip": ip,
                "port_immediate_va": pe.offset_to_va(raw_ptr + port_offset),
                "current_port": port,
                "format_va": f"0x{format_va:08x}",
                "format_string": format_text,
            })
    return sites


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    if "--help" in sys.argv or "-h" in sys.argv:
        print(__doc__)
        return 0
    path = Path(sys.argv[1])
    pe = PE(path)
    sites = scan(pe)
    if "--json" in sys.argv:
        print(json.dumps(sites, indent=2))
        return 0 if sites else 1
    if not sites:
        print(f"{path.name}: no master endpoint builder found")
        return 1
    for site in sites:
        print(f"{path.name}: master endpoint builder in {site['section']}")
        print(f"  function VA          : 0x{site['function_va']:08x}")
        print(f"  baked endpoint       : {site['current_ip']}:{site['current_port']}")
        print(f"  format string        : {site['format_string']!r} at {site['format_va']}")
        print(f"  port immediate VA    : 0x{site['port_immediate_va']:08x}")
        print("  blob immediates      :")
        for va, value in zip(site["blob_immediate_vas"], site["blob_immediates"]):
            print(f"    0x{va:08x}  {value}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
