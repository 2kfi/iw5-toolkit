# ADR-0007: In-memory master endpoint override in the client fork

Status: accepted, 2026-12-04. Extends ADR-0006.

## Context

ADR-0003 kept configuration external to the executable. That works for the stock client, where the
host file and a generated `config_mp.cfg` are enough, but the client's master-server lookup is not
configurable at all: the engine builds `204.216.214.159:20810` from two XORed 16-byte blobs and the
port literal `0x514a` (see `../reverse-engineering/IW5_MOD.md`, CONFIRMED).

`net_masterServerPort` is a registered dvar name, but no code references it, so it cannot redirect
the lookup. The endpoint is an IP literal, so a hosts-file redirect cannot move it either. A
private master server is therefore unreachable from a modded client unless the client itself is
changed.

Two ways to change it exist: own the baked address locally, or rewrite the endpoint the engine
builds.

## Decision

In the client fork (`2kfi/open-iw5`), add a `[master] endpoint` configuration key that rewrites the
endpoint builder in memory.

- The builder is located by pattern, not by a fixed address: the eight `movl $imm32` immediates
  whose XOR is a dotted quad, followed by the `push $port` and the `"%s:%hu"` push. The scanner is
  portable and unit tested, and the same algorithm runs offline in
  `2kfi/iw5-toolkit` (`iw5c/tools/master_endpoint_scan.py`).
- Blob B is rewritten so that `A ^ B` is the wanted address, and the port literal is replaced. Blob
  A is left alone, so the change is limited to four 32-bit immediates and one port.
- The patch is applied after the engine is mapped into the process and before it initializes.
- The shipped file on disk is never modified.

The stock client keeps its baked endpoint. A local master server on `204.216.214.159:20810`
remains a valid server-side alternative and needs no client change.

## Consequences

- The client can talk to a private master server, which is the point of the whole project.
- The override depends on the engine using the same construction. If a future build changes it, the
  scanner fails, the client logs an error and keeps the baked endpoint instead of guessing.
- A hostname is resolved to an IPv4 address at startup, because the engine can only build an IP
  literal. There is no runtime DNS.
- The rule from ADR-0003 that the shipped binary is never patched still holds: this is an in-memory
  change in our own client, not a modification of the game files.
