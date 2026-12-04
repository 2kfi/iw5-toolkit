# Evidence ledger

Classification: **CONFIRMED** (directly demonstrated), **STRONGLY INFERRED** (multiple independent
observations), **UNKNOWN** (not established).

| # | Claim | Evidence | Class |
| --- | --- | --- | --- |
| E1 | `iw5-mod.exe` is PE32 i386, image base `0x400000`, sha256 `f7d93430…` | PE parse + `file` + `sha256sum` | CONFIRMED |
| E2 | It imports 223 functions from 10 DLLs including WS2_32, no `steam_api.dll` | REA `inspect_pe_imports` (`ev_9dcdfc8a…`) | CONFIRMED |
| E3 | Steam is loaded dynamically (`steam_api.dll` string, `LoadLibrary*` imports) | strings + import table | CONFIRMED |
| E4 | Demonware auth/lobby/STUN hostnames are compiled in | strings `0xa592014` etc. | CONFIRMED |
| E5 | Demonware service classes exist (bdLSGHello, bdStorage, bdDediAuth, …) | MSVC RTTI names | CONFIRMED |
| E6 | The client queries a "master server" and consumes `getbotsResponse` | strings + disassembly `0xa727107` | CONFIRMED |
| E7 | The master endpoint is `204.216.214.159:20810` | `0xa71b66d` XORs two 16-byte stack blobs (`0x62517f79/0x17635cf8/0x01a8c73e/0xd6383dbe` with `0x4c654f4b/0x39556dca/0x2f9cf60c/0xd601088f`), yielding the ASCII IP; `va("%s:%hu", host, 0x514a)` formats it, port `0x514a` = 20810 | CONFIRMED (static) |
| E7a | The endpoint is passed to the engine's address parser, not used as text | `call *0xa41f9a4` at `0xa71b725`, return value tested for success; call sites `0xa72714d`, `0xa7291ca` | CONFIRMED |
| E8 | `.payload` is runtime-materialised | section table: virtual 160 MiB, raw size 0 | CONFIRMED |
| E9 | DP master protocol framing/semantics | `master-server/src/**` + our tests | CONFIRMED |
| E10 | Demonware TCP framing details | `open-iw5` reference implementation only | STRONGLY INFERRED |
| E11 | Demonware ports and field values used by iw5-mod | none | UNKNOWN |
| E11a | `net_masterServerPort` is registered by name but not read by the endpoint builder | name listed in the dvar-name table at `0xa4040c8`; no code reference to the string; builder uses the immediate `0x514a` | STRONGLY INFERRED |
| E12 | Steam appids 42680/42690 | strings | CONFIRMED |
| E13 | SAPIE is a Steam API replacement on TCP 47584 with its own protobuf protocol | SAPIE `README.md`, `docs/PROTOCOL.md`, `proto/sapie.proto` | CONFIRMED |
| E14 | SAPIE has no addon/plugin API | source tree has a single `cmd/sapie-server/main.go`, no extension registry; grep for plugin/addon finds only plan/notice text | STRONGLY INFERRED |
| E15 | `master-server` allows 25 servers/IP and 10 per IP per game | `server_list.hpp` template arg `25`, `elimination_handler.cpp` `MAX_SERVERS_PER_GAME = 10` | CONFIRMED |
| E16 | The reference master server holds no Demonware role | its services are DP commands only | CONFIRMED |

## Prior-session evidence

`handoff.md` records Ghidra pseudocode evidence ids for `FUN_0xa7006bf`, `FUN_0xa6f7071`,
`FUN_0xa6fb614`, `FUN_0xa6f6e0c`, `FUN_0xa6f6ca1` and the CD-key push sites. Those addresses are
cited in `FUNCTION_MAP.md` as REPORTED. They were not re-derived here because the REA Ghidra
session timed out on this image; treat them as unverified until a Windows runtime or a working
decompiler session re-checks them.

## Reproducing the observations

```bash
sha256sum iw5-mod/iw5-mod.exe
file iw5-mod/iw5-mod.exe
strings -n 5 iw5-mod/iw5-mod.exe | grep -i demonware
python3 -c "…PE section table…"     # see INVENTORY.md
objdump -d -M intel iw5-mod/iw5-mod.exe | grep -n 0xa5a4020
python3 iw5c/tools/resolve_endpoint.py     # -> 204.216.214.159:20810
```

Loopback protocol behaviour is demonstrated by `dpmaster/tests/test_integration.cpp`.

## Deliberately not done

- No traffic was sent to production Demonware, Steam or master services. In particular the
  resolved master endpoint was **not contacted**; it was derived statically.
- No binary was patched, and no anti-cheat/DRM logic was touched.
- No protocol field was invented to fill a gap; unknown items are labelled UNKNOWN.
