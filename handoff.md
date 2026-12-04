# Handoff — REA IW5

## CURRENT STATE (authoritative, 2026-12-04)

**Current focus: the client.** The server side is verified and stable; the client is the open
frontier. The client's configuration layer is written and parser-tested, but the client has never
been compiled, so everything that happens in game is still unverified.

| Tree | GitHub repo | What it is | State |
| --- | --- | --- | --- |
| `iw5-toolkit/` | `2kfi/iw5-toolkit` | This repo: `iw5c/`, `dpmaster/`, `dwstub/` + project docs | 11/11 ctest, docs gate ok |
| `iw5c/` | — | External tooling for the **stock** client: config generation, endpoint resolver, docs gate | 5/5 ctest, docs gate ok |
| `dpmaster/` | — | Clean-room DP master server, kept as an independent oracle | 3/3 ctest |
| `dwstub/` | — | DemonWare framing stub + capture runbook | 3/3 ctest |
| `master-server-fork/` | `2kfi/master-server` (`rea-fork`) | GPLv3 fork of `alterware/master-server`, branch `rea-fork`, from `4b2a09a` | builds; **12/12** loopback tests |
| `open-iw5-fork/` | `2kfi/open-iw5` (`rea-client`) | **Focus**: configurable client fork of open-iw5, branch `rea-client` | parser tests pass; **not built on Windows** |
| `iw5-mod/`, `master-server/`, `open-iw5/` | — | Supplied inputs | unmodified |

Evidence classes used throughout: **CONFIRMED** (observed in the supplied artifact or a test),
**STRONGLY INFERRED**, **UNKNOWN**. Tests in this repo are unit/loopback tests; nothing here is
verified in a running game.

## Client status (focus)

Full feature table with evidence classes: `2kfi/open-iw5` → `docs/STATUS.md`.

| Area | State |
| --- | --- |
| INI parser, validation, quoting, duplicates, escaping | CONFIRMED — `tests/run_tests.sh` passes |
| `[client] mode`, `[paths]`, `[dvars]`, `[commands]` parsing | CONFIRMED — unit tests |
| `[master] endpoint` and `[steam] api` parsing | CONFIRMED — unit tests |
| Master endpoint override (patch the engine's endpoint builder) | implemented; CONFIRMED against the supplied `iw5-mod.exe` — the scanner finds the builder at `0xa71b693` and the patch resolves to the configured address; in-game effect UNKNOWN |
| Steam master-server interface speaks the DP master protocol | implemented (heartbeat → getinfo challenge → infoResponse); portable protocol tests pass; in-game effect UNKNOWN |
| External `steam_api.dll` (SAPIE) used instead of the built-in API | implemented, UNKNOWN in game |
| Mode precedence (CLI > config > launcher) | implemented, UNKNOWN in game |
| Config discovery (`-config=`, next to exe) | implemented, UNKNOWN in game |
| `[paths]` self-restart with `+set fs_basepath/fs_game` | implemented, STRONGLY INFERRED |
| `[dvars]`/`[commands]` via `Cbuf_AddText` after `post_load` | implemented, ordering UNKNOWN |
| Windows build and config tests | GitHub Actions on `2kfi/open-iw5` (`.github/workflows/build.yml`), artifact `open-iw5-client-win32`; first green run `47289946423`; the test gates are `2kfi/open-iw5` → `docs/GATES.md` |

Reverse engineering of `iw5-mod.exe` (standalone build with the engine inside, Special Ops and
campaign content) is in `iw5c/docs/reverse-engineering/IW5_MOD.md`, with the tools in
`iw5c/tools/` (`pe_map.py`, `master_endpoint_scan.py`, `dvar_names.py`).

Blockers, all environmental: no Windows runtime or Wine locally, premake version mismatch, and the
engine binary must sit in the current working directory with SHA-256
`f271c305117b79242e254e9f64bd5aa2993cac8e57975243ebd44cd576418d20`.

## Server fork (verified)

Built with the workspace premake + clang (the workspace copy is at `../tools/premake/premake5`):

```bash
cd master-server-fork
premake5 --cc=clang gmake2
make -C build config=release_amd64 -j"$(nproc)"
python3 tests/integration.py        # 12/12
```

16 defects fixed relative to upstream (empty `getservers` reply, port validation, atomic stop,
console overread, kill-list key/blank-line bugs, stale `dead` entries, aliasing/unaligned reads,
log count, plus the two limits changes below). Details and the full table: `docs/FORK.md`.

Runtime limits, read once per process, `0` = unlimited:

| Variable | Default | Behaviour at the cap |
| --- | --- | --- |
| `AW_MAX_SERVERS_PER_IP` | 25 | new heartbeat refused; existing entries stay |
| `AW_MAX_SERVERS_PER_GAME` | 10 | oldest entries by heartbeat removed; address is the tie-break |

Per-game eviction uses a `std::map<(game_type, ip), entries>` snapshot and a stable sort, so it no
longer depends on `unordered_map` order. Tests cover rejection, unlimited mode, oldest-first
eviction, per-game isolation and invalid-value fallback.

Not tested: the multi-packet `getservers` path (needs `AW_MAX_SERVERS_PER_IP=0` and many
registrations), sanitizers, Windows.

## Client fork (written, parser-tested, not built)

`open-iw5-fork/` adds `iw5-client.ini`, selected with `-config=<path>` or found next to the exe:

```ini
[client]
mode = multiplayer          ; ask | multiplayer | singleplayer (mp/sp accepted)

[paths]                     ; startup-only, forwarded before FS init
basepath = C:\Program Files (x86)\Call of Duty MW3
game = mods/mp_example

[dvars]
net_port = 27015

[commands]
seta sv_maxclients 18
```

- **Mode precedence:** CLI flags > `[client] mode` > HTML launcher.
- **`[paths]`:** relative basepath resolves against the config file; `game` must be relative.
  The host restarts itself once with `+set fs_basepath ... +set fs_game ...`, guarded by
  `IW5_CLIENT_PATHS_FORWARDED`. Queuing `seta` after `post_load` would be too late for mod
  mounting. Mechanism is **strongly inferred** from `GetCommandLineA` imports in the supplied
  binaries plus open-iw5's in-process engine mapping; not observed in game.
- **`[dvars]` / `[commands]`:** queued with `Cbuf_AddText` after `module_loader::post_load`.
  Ordering is **UNKNOWN** in game.
- **Endpoint is deliberately not configurable.** The engine builds `204.216.214.159:20810` from
  immediates at `0xa71b66d`, ignoring `net_masterServerPort`; it is an IP literal, so hosts
  redirection cannot move it. See `open-iw5-fork/docs/CONFIG.md` and
  `iw5c/docs/reverse-engineering/EVIDENCE.md` E7/E7a.

Verified here: `open-iw5-fork/tests/run_tests.sh` → all checks passed (modes, CRLF, comments,
quoting, duplicates, invalid names, commands, `[paths]` resolution/validation, escaping, missing
file, shipped example). The same tests can be built as `open-iw5-config-tests` on Windows.

Build steps for Windows are in `open-iw5-fork/docs/BUILD_WINDOWS.md`. Nothing in that runbook was
executed: there is no Windows runtime, MSVC or Wine in this workspace.

## Blockers and known unknowns

- **No Windows runtime.** The client cannot be compiled or run here; open-iw5 is Win32/x86 MSVC
  only. `open-iw5-fork` submodules were deliberately not initialized (large).
- **Premake version mismatch.** The repo ships `tools/premake5.exe` (5.0.0-beta2); premake
  5.0.0-beta8 rejects `FatalCompileWarnings` at `premake5.lua:75`. Use the bundled beta2, or switch
  the flag to `fatalwarnings "All"` when using newer premake. See the runbook.
- **RE tooling:** the Ghidra RPC times out on the 6.4 MB `iw5-mod.exe`; static work uses `objdump`
  and Python PE parsing.
- **bdAuth framing** is still a hypothesis in `dwstub/`; the capture runbook
  (`docs/CAPTURE_RUNBOOK.md`) describes how to replace it with observed framing. No production
  service has been contacted.
- **Client runtime layout:** the loader reads `iw5mp_server.exe` from the **current working
  directory** and verifies SHA-256 `f271c305117b79242e254e9f64bd5aa2993cac8e57975243ebd44cd576418d20`.
  It is not read from the exe folder.
- **Open:** multi-packet `getservers`; in-game `[paths]`/dvar application; whether any later engine
  code compares the resolved endpoint port against `net_masterServerPort`.

## Reference facts

- `iw5-mod.exe` SHA-256: `f7d93430f59d281cf129b36b90044c63522cf6e2c0eeb2991b5d0dad42b61fda`
- `iw5mp_server.exe` SHA-256 (required): `f271c305117b79242e254e9f64bd5aa2993cac8e57975243ebd44cd576418d20`
- Resolved master endpoint: `204.216.214.159:20810`; port literal `0x514a` = 20810; builder
  `0xa71b66d`; endpoint parser slot `0xa41f9a4`.
- `python3 iw5c/tools/resolve_endpoint.py` prints the resolved endpoint.
- `python3 iw5c/tools/check_docs.py` is the documentation gate; `--self-test` covers the tool.
- SAPIE reference pinned at `d4013b4c`.

## Commands

```bash
# toolkit (iw5c, dpmaster, dwstub)
cd iw5-toolkit && python3 iw5c/tools/check_docs.py
for c in iw5c dpmaster dwstub; do
  cmake -S $c -B build/$c -DCMAKE_BUILD_TYPE=Release && cmake --build build/$c -j
  ctest --test-dir build/$c --output-on-failure
done

# server fork
cd master-server-fork && python3 tests/integration.py

# client parser tests (Linux/macOS)
cd open-iw5-fork && tests/run_tests.sh
```

## Next steps, in order

Client first — everything here is blocked on a Windows runtime, so start it as soon as one is
available:

1. Build `open-iw5-fork` on Windows: the GitHub Actions workflow on `2kfi/open-iw5` does this and
   uploads `open-iw5-client-win32`; fix compile errors, especially the new `client_config*` and
   `master_endpoint*` files and `main.cpp`.
2. Run `open-iw5-config-tests.exe` from the repo root.
3. Smoke-test `-multiplayer` + `[client] mode`, then a `[paths]` mod folder; use open-iw5's `path`
   console command to prove the search path includes the mod. Record the result in
   `2kfi/open-iw5` → `docs/STATUS.md` and `docs/CONFIG.md`, and change the evidence class if
   observed.
4. Smoke-test `[master] endpoint` against a local master server (`2kfi/master-server` or
   `dpmaster/`): the client should list the private server instead of the public one.
5. Smoke-test `[steam] api` with SAPIE's `steam_api.dll` and `sapie_server.txt`.

SP content, still open:

6. Work out how the engine mounts the Special Ops and campaign DLC (see
   `iw5c/docs/reverse-engineering/IW5_MOD.md`, open questions 1 and 2) and turn it into
   `[paths]`/`[dvars]` support so SP can host `so_survival` and the campaign.

Server side, in parallel (no Windows needed):

7. Exercise the fork's multi-packet `getservers` path with `AW_MAX_SERVERS_PER_IP=0`.
8. Capture the bdAuth handshake with `dwstub/` and update the framing hypothesis.

## Scope boundaries

No binary patching to skip authentication, no anti-cheat/DRM circumvention, no auth bypass, and no
contact with production game services. Endpoint redirection work stays server-side or explicitly
documented as unimplemented.
