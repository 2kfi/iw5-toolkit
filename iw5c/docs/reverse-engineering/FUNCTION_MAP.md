# Function map

Confidence column: **CONFIRMED** = directly observed in this session (disassembly or bytes);
**REPORTED** = recorded by the prior investigation (`handoff.md`) but not re-verified here;
**INFERRED** = deduced from strings/structure.

| Address | Name / purpose | Evidence | Confidence |
| --- | --- | --- | --- |
| `0xa727107` | Command handler that contacts a "master server", retries, then reports `Failed to get the master server` / `Got %zu names from the master server`. Stack-frame 0x13b4, calls `0xa71b66d`. Correlates with the `getbots` command and `getbotsResponse` handling. | `objdump` disassembly at `0xa727107`; string xrefs `0xa72715e`, `0xa7271b9` | CONFIRMED (structure), INFERRED (exact command name mapping) |
| `0xa71b66d` | Builds the master endpoint. Two 16-byte blobs are stacked and combined with `xorps`, producing `204.216.214.159`; `va("%s:%hu", host, 0x514a)` at `0xa71b714` yields `204.216.214.159:20810`; the string is passed to the engine address parser via `call *0xa41f9a4` and the result is returned as a success bool. | `objdump` `0xa71b68f`–`0xa71b73f`; `iw5c/tools/resolve_endpoint.py` | CONFIRMED |
| `0xa41f9a4` | Runtime function pointer slot in `.payload` used as the address parser (`f("ip:port") -> bool`). Target is only bound at runtime, so the concrete engine function is UNKNOWN. | indirect `call` at `0xa71b725`; slot has no static value (`.payload` raw size 0) | CONFIRMED (role), UNKNOWN (callee) |
| `0xa727107` call site `0xa72714d` | Boot/command path: clears a 6-dword block, resolves the master endpoint, and on failure prints `Failed to get the master server`; on success calls `0xa71b7cf` (address comparison) and then reports the bot-name count. | `objdump` `0xa727139`–`0xa7271c5` | CONFIRMED |
| `0xa7291b0` call site `0xa7291ca` | Second consumer of the same endpoint builder, in the bot-name/download path (`0xa5a3e98`, `0xa5a3eac`). | `objdump` `0xa7291b0`–`0xa729210` | CONFIRMED |
| `0xa6fb614` | `exec <file>` console command; chooses `config_mp.cfg` vs `config.cfg` by game mode and executes it. | prior session | REPORTED |
| `0xa7006bf` | `demonware::service_server` constructor: registers 11 services, adds `mw3-pc-auth.prod.demonware.net`, `mw3-pc-lobby.prod.demonware.net`, and the STUN host list. | prior session; hostnames independently re-confirmed by strings | REPORTED |
| `0xa6f6e0c` | Builds the `iw5-mod-CD-Key` identity string (adapter MAC + machine GUID + DPAPI blob + volume serial). | prior session | REPORTED |
| `0xa6f7071` | DPAPI `CryptProtectData` with entropy `Alter-Ware-IW5-mod-Auth`, `CRYPTPROTECT_LOCAL_MACHINE`; failure is non-fatal. | prior session | REPORTED |
| `0xa6f6ca1` | Reads/creates `iw5-guid.dat`, appends `szHwProfileGuid`. | prior session | REPORTED |

## Notes on technique

- Ghidra 12.2 (via REA) imported the binary but its RPC reads exceeded the 30 s tool budget on the
  6.4 MB image; targeted `objdump` windows and byte searches were used instead. This limits
  function-level coverage, not the correctness of the addresses above.
- `.main` is iw5-mod's own code; `.payload` is a runtime-materialised engine image and is empty
  on disk, which is why engine functions cannot be disassembled from the file.
