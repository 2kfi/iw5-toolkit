#!/usr/bin/env python3
"""Reproduce iw5-mod.exe's obfuscated master endpoint without running the binary.

The endpoint is not stored as text. At 0xa71b66d two 16-byte blobs are materialised on the
stack and combined with `xorps`; the result is formatted by `va("%s:%hu", host, 0x514a)`.
This script XORs the same constants so the value can be audited independently.

Sources (objdump, iw5-mod.exe):
  0xa71b693  movl $0x62517f79,-0x28(%ebp)   \
  0xa71b69a  movl $0x17635cf8,-0x24(%ebp)    > blob A, stored at -0x20
  0xa71b6ad  movl $0x01a8c73e,-0x28(%ebp)   |
  0xa71b6b4  movl $0xd6383dbe,-0x24(%ebp)   /
  0xa71b6c7  movl $0x4c654f4b,-0x28(%ebp)   \
  0xa71b6ce  movl $0x39556dca,-0x24(%ebp)    > blob B, stored at -0x40
  0xa71b6de  movl $0x2f9cf60c,-0x28(%ebp)   |
  0xa71b6e6  movl $0xd601088f,-0x24(%ebp)   /
  0xa71b70e  xorps  -0x40(%ebp),%xmm1        ; A xor B -> host

No network access, no binary patching.
"""

import struct

BLOB_A = (0x62517F79, 0x17635CF8, 0x01A8C73E, 0xD6383DBE)
BLOB_B = (0x4C654F4B, 0x39556DCA, 0x2F9CF60C, 0xD601088F)
PORT = 0x514A  # pushed at 0xa71b706, formatted with %hu


def main() -> int:
    a = b"".join(struct.pack("<I", value) for value in BLOB_A)
    b = b"".join(struct.pack("<I", value) for value in BLOB_B)
    host = bytes(x ^ y for x, y in zip(a, b)).rstrip(b"\0").decode("ascii")
    print(f"{host}:{PORT}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
