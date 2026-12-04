# dpmaster — DP (id Tech) master server

A dependency-free C++17 implementation of the master-server protocol the IW5 client uses for server
discovery. It is a discovery service only; it is not a Demonware backend.

## Build and run

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure

./build/dpmaster --config config/dpmaster.ini
```

`--port` overrides the configured port, `--print-config` prints the effective settings,
`--help` lists options. Default configuration path is `./dpmaster.ini` if present.

## Protocol support

| Command | Direction | Implemented |
| --- | --- | --- |
| `getservers <game> <protocol>` | client → master | yes |
| `heartbeat` | game server → master | yes |
| `getinfo <challenge>` | master → game server | yes |
| `infoResponse <infostring>` | game server → master | yes |
| `getbots` | client → master | yes |
| `patchKillList` / kill list / statistics web API | AlterWare extensions | not needed by the client, omitted |

Wire format and lifecycle are documented in `../iw5c/docs/reverse-engineering/PROTOCOLS.md`
and reproduced from the reference implementation's behaviour.

## Configuration (`config/dpmaster.ini`)

| Key | Default | Meaning |
| --- | --- | --- |
| `server.bind` | `0.0.0.0` | Bind address |
| `server.port` | `20810` | UDP port |
| `server.log_level` | `info` | `error`/`warn`/`info`/`debug` |
| `server.stats_file` | empty (off) | JSON stats output path |
| `server.stats_interval_sec` | `300` | Stats write period |
| `server.bot_names_file` | empty | Newline-separated names served for `getbots`; empty uses a built-in list |
| `limits.max_servers_per_ip` | `25` | `0` = unlimited |
| `limits.max_servers_per_game` | `10` | Per IP per game; `0` = unlimited |
| `limits.ping_interval_ms` | `100` | `getinfo` scheduling period |
| `limits.ping_burst` | `20` | Max pings per tick |
| `limits.pending_timeout_sec` | `120` | Unanswered ping expiry |
| `limits.registered_timeout_sec` | `900` | Stale registration expiry |
| `limits.t7_min_protocol` | `7` | T7 protocol floor |
| `limits.bad_name_substrings` | `http,discord.gg` | Comma-separated name filter |

Every option is implemented; unknown keys are rejected at startup.

## Limitations

- IPv4 only, matching the protocol.
- The AlterWare kill-list and HTTP statistics endpoints are intentionally absent.
- Verified against its own loopback tests and the client probe, never against the retail game
  (no Windows runtime here).
