# REA-IW5 — Project status

Updated: 2026-12-04

## Current objective

**Focus on the client.** The server side is verified and stable; the client is the open frontier.
Deliver (a) a configurable IW5 client configuration toolchain under `iw5c/` and
(b) a compatible, self-hosted service implementation under `dpmaster/`, with the
protocol boundaries established from binary and source evidence. The Demonware plane has a
capture-only observer under `dwstub/`; no Demonware service is claimed.

The client itself lives in [`2kfi/open-iw5`](https://github.com/2kfi/open-iw5) (branch `rea-client`);
its feature-by-feature status is `docs/STATUS.md` in that repository. The short version: the
configuration layer is written and parser-tested, the client has never been compiled, so every
in-game behaviour is still UNKNOWN or STRONGLY INFERRED.

## Completed work

| Area | State | Evidence |
| --- | --- | --- |
| Workspace inventory | done | `iw5c/docs/reverse-engineering/INVENTORY.md` |
| `iw5-mod.exe` identity/imports/sections | done | PE parse via REA + `objdump`; sha256 `f7d93430…` |
| Master-server protocol (DP / id Tech) | done | `master-server/src/**` (GPLv3, read-only reference) |
| Demonware client stack present in client | done | RTTI + hostnames in `iw5-mod.exe` |
| Steam API usage in client | done | dynamic `steam_api.dll` loading strings |
| SAPIE inspection (branch, protocol, extension points) | done | `2kfi/SAPIE` @ `d4013b4c`, `proto/sapie.proto`, `docs/PROTOCOL.md` |
| DP master server implementation | done | `dpmaster/` |
| Client configuration tool + probe | done | `iw5c/` |
| Unit + loopback integration tests | done | `docs/TESTING.md` in both repos |
| Cross-binary interop (`dpmaster` + `iw5c probe`) | done | 1 registered server returned with the exact endpoint; see TESTING docs |
| Demonware capture stub (`dwstub/`) | done | TCP observer, framing probe, canned replies; 3/3 tests pass; docs/FRAMING.md, docs/CAPTURE_RUNBOOK.md |
| Configurable client fork (`open-iw5-fork/`) | in progress | `2kfi/open-iw5`, branch `rea-client` (PR #1); INI parser + mode/dvar/command wiring + `[paths]` forwarding + `[master] endpoint` override + `[steam] api`; parser tests pass; Windows CI build on GitHub Actions; client build not run locally (Windows-only) |
| `iw5-mod.exe` reverse engineering | in progress | `iw5c/docs/reverse-engineering/IW5_MOD.md`; standalone open-iw5-style build with the engine inside; master endpoint builder mapped; 2364 dvar names extracted; Special Ops (`so_survival`) and campaign content present |
| Upstream server fork (`master-server-fork/`) | in progress | `2kfi/master-server`, branch `rea-fork` (PR #1) from `4b2a09a`; 16 defects fixed; 12/12 loopback protocol tests pass; runtime caps; `docs/FORK.md` |
| Documentation consistency gate | done | `iw5c/tools/check_docs.py`; ctest `docs`, `docs_selftest`; fails on stale endpoint claims and broken index links |
| Master endpoint resolved | done | `204.216.214.159:20810` from `0xa71b66d`; `iw5c/tools/resolve_endpoint.py` |

## Resolved findings

- The client's master-server endpoint is **`204.216.214.159:20810`**. `0xa71b66d` XORs two
  16-byte stack blobs into the ASCII IP and formats it with `va("%s:%hu", host, 0x514a)`; the
  result goes to the engine address parser (`call *0xa41f9a4`). Confirmed statically, reproducible
  offline with `iw5c/tools/resolve_endpoint.py`; the endpoint was not contacted.
- The builder can be located **without a hardcoded address**: the eight `movl $imm32` immediates
  whose XOR is a dotted quad, followed by the port literal and the `"%s:%hu"` push. Implemented in
  `iw5c/tools/master_endpoint_scan.py` and in the client's `src/utils/master_endpoint.cpp`, and
  verified against the supplied `iw5-mod.exe`.
- `net_masterServerPort` is a registered dvar name but **no code references it**, so the lookup is
  not dvar-driven. The clean dedicated server (`iw5mp_server.exe`) has no baked endpoint at all and
  takes the master from the Steam master-server interface.
- The endpoint **can** be overridden in the client fork: the XOR blobs and the port literal are
  rewritten in memory (`[master] endpoint`, ADR-0007). The shipped file is never modified.

## Blockers

- No Windows or Wine runtime in this environment → the Windows binaries cannot be executed, so
  no client-side runtime verification is possible here. All client-side claims are static.
- No capture of live Demonware or master-server traffic is permitted (production services are
  out of scope by instruction), so Demonware wire semantics beyond the open-iw5 reference
  implementation remain **STRONGLY INFERRED / UNKNOWN**.

## Technical decisions

- ADR-0001 — separate master-server, Demonware and Steam/SAPIE concerns.
- ADR-0002 — reimplement the DP master protocol rather than copy `master-server/` sources.
- ADR-0003 — client configuration external to the executable (INI + generated `config_mp.cfg`
  and hosts block), no binary patching.
- ADR-0004 — SAPIE integration as a separate sidecar concern, not a Demonware backend.

## Repository layout

| Repository | Branch | Contents |
| --- | --- | --- |
| `2kfi/iw5-toolkit` | `main` | This repo: `iw5c/`, `dpmaster/`, `dwstub/`, `handoff.md`, `PROJECT_STATUS.md` |
| `2kfi/master-server` | `rea-fork` | Fork of `alterware/master-server`; PR #1 into `master` |
| `2kfi/open-iw5` | `rea-client` | Fork of `SammyEnigma/open-iw5`; PR #1 into `master` |

## Next priorities

Client first (all blocked on a Windows runtime):

1. Build `2kfi/open-iw5` on Windows, fix compile errors in `src/utils/client_config*` and
   `src/main.cpp`, and run `open-iw5-config-tests.exe`.
2. Verify mode selection, `[paths]` mod mounting (via the engine's `path` command) and
   `[dvars]`/`[commands]` application in game; promote the matching rows in
   `2kfi/open-iw5` → `docs/STATUS.md` from UNKNOWN to CONFIRMED.

Server side (no Windows needed):

3. Exercise the fork's multi-packet `getservers` path (`AW_MAX_SERVERS_PER_IP=0` with many
   registrations).
4. Runtime-verify the stock client against a local master server on Windows/Wine.
5. Capture the bdAuth handshake with `dwstub/` to replace the reference framing
   hypothesis with observed framing, then decide if a Demonware service is implementable.
6. Confirm at runtime the engine parser behind `0xa41f9a4` and whether any later code compares the
   resolved port against `net_masterServerPort`.
