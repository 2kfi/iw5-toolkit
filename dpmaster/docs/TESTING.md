# Testing - `dpmaster`

| Area | Status |
| --- | --- |
| Packet encode/decode and chunking | Implemented, built, unit tested |
| Info-string parsing | Implemented, built, unit tested |
| Registration lifecycle (heartbeat -> ping -> infoResponse) | Implemented, built, unit + integration tested |
| Per-IP and per-game quotas, expiry, name filter, T7 floor | Implemented, built, unit tested |
| UDP server end to end (loopback, two sockets) | Integration tested |
| `getbots` | Integration tested |
| Stats JSON | Implemented, not covered by tests |
| Against the retail game client | **Not verified** (no Windows runtime) |

## Commands

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Observed 2026-12-03: clean build with `-Wall -Wextra -Wpedantic`; 3/3 tests pass in ~0.15 s.

### `test_protocol`
Framing round-trip, parameter splitting, empty-list EOT, exact 7-byte entry bytes, 300-entry
chunking (only the last packet carries EOT, bodies a multiple of 7, <= 1400 + one entry), info
string parsing.

### `test_registry`
Full lifecycle, clients-minus-bots clamping, challenge mismatch, stray/unknown-game rejection,
per-IP limit and `0 = unlimited`, per-game cap enforced during prune, bad-name filter, T7 protocol
floor, pending expiry, heartbeat refresh preserving registration.

### `test_integration`
Real UDP sockets on 127.0.0.1: heartbeat from a fake game server, master `getinfo`, fake
`infoResponse`, then a client `getservers` for a non-matching protocol (empty EOT listing) and for
the matching protocol (exactly the registered endpoint), plus `getbots`.

## Cross-binary end-to-end check (observed 2026-12-03)

`dpmaster` + a Python UDP game server that sends `heartbeat`, answers `getinfo` with
`infoResponse`, and `iw5c probe`:

```
[info] registered IW5 (1): 127.0.0.1:58309 - Loopback Test
[info] getservers IW5 protocol 1 -> 1 server(s) in 1 packet(s)
master 127.0.0.1:20911 returned 1 server(s) (EOT)
  127.0.0.1:58309
```

Note: a DP command has no space after `FF FF FF FF` (`...heartbeat`, not `... heartbeat`); a stray
space makes the command empty, exactly as in the reference implementation.

## Manual run

```bash
./build/dpmaster --config config/dpmaster.ini --print-config
./build/dpmaster --config config/dpmaster.ini
```
