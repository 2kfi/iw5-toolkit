# dwstub — Demonware-plane traffic observer

`dwstub` listens on a local TCP port and records exactly what an IW5 client sends towards its
Demonware auth endpoint: timestamps, per-connection raw streams, hexdumps, and a candidate decode of
the reference framing.

It is deliberately **not** a Demonware service. No handshake, checksum or reply is generated from
guesswork. The only responses it can send are byte sequences you supply yourself, so a capture can
be replayed step by step while you learn the real handshake.

## Build and run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

./build/dwstub --config config/dwstub.ini
```

Options: `--config <path>`, `--port <port>`, `--print-config`, `--version`, `--help`.
Without `--config` it loads `./dwstub.ini` if that file exists.

## Configuration

| Key | Default | Meaning |
| --- | --- | --- |
| `stub.bind` | `0.0.0.0` | TCP bind address (use `127.0.0.1` for local-only captures) |
| `stub.port` | `3074` | TCP port. **3074 is an example; the real bdAuth port is UNKNOWN** |
| `stub.max_frame_bytes` | `1048576` | Largest length field accepted by the framing probe |
| `stub.output_dir` | `dwstub-capture` | Capture directory (created if absent) |
| `stub.reply_hex_file` | empty | Canned replies, one hex string per line |
| `stub.reply_on` | `never` | `never`, `connect` (send next reply on accept) or `data` (on each received chunk) |
| `stub.log_level` | `info` | `error`/`warn`/`info`/`debug` |

Unknown keys and invalid values are rejected at startup.

## Capture layout

```
dwstub-capture/
├── session.log     # per-chunk hexdump, ASCII runs, candidate frame summaries, decode notes
└── conn-1.bin      # raw bytes of connection 1 (conn-2.bin, ...)
```

`session.log` records, for each received chunk, its session offset, a 16-byte-per-line hexdump, any
printable strings, and either a `[frame]` line or a `[decode]` note explaining why the reference
framing did not fit. A `[decode]` note is itself useful evidence: it means the client's real framing
differs from the reference.

## Pointing the client at it

`iw5c` can already emit the hosts block for the Demonware names compiled into `iw5-mod.exe`
(`[backend.demonware]` in the client INI). Sequence:

1. Start `dwstub` on a local or LAN address, on a port you are prepared to test.
2. Add the Demonware service name(s) to the client's hosts block, pointing at the stub.
3. Start the game and watch `session.log` / `conn-*.bin`.
4. If nothing arrives, the port assumption is wrong — the client's real port is **UNKNOWN** and
   must be found from a full capture (e.g. a local packet capture), not guessed here.

This stays on locally controlled endpoints only. No third-party infrastructure is contacted.

## What the framing probe claims

The decoder tests one hypothesis taken from the open-iw5 reference client:

```
int32  size            little-endian, payload size
uint8  encrypted
int32  seed            only when encrypted
payload:
  encrypted: int32 checksum | uint8 type | service payload
  plain:     uint8 type | service payload
```

Everything except the first four bytes is a hypothesis for *this* client. `docs/FRAMING.md` states
which parts are evidenced and how a capture would refute them.

## Capture procedure

See `docs/CAPTURE_RUNBOOK.md` for the full sequence: self-test, port discovery from a local packet
capture, observe-only pass, log interpretation table, optional canned replay, and which project
document to update with each result.

## Limitations

- IPv4 and TCP only; STUN/UDP signalling by the Demonware stack is out of scope here.
- Not verified against `iw5-mod.exe`: no Windows runtime in this environment.
- Canned replies are replayed verbatim; they do not adapt to client state, and the tool never
  claims a session was established.
