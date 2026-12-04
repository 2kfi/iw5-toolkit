# Documentation index

## Reverse engineering

| File | Contents |
| --- | --- |
| `reverse-engineering/INVENTORY.md` | files, binaries, sections, imports, build metadata |
| `reverse-engineering/ARCHITECTURE.md` | the four planes and how they are kept apart |
| `reverse-engineering/FUNCTION_MAP.md` | analysed addresses: endpoint builder, consumers, auth helpers |
| `reverse-engineering/NETWORK_MAP.md` | transports, hostnames, ports, resolved master endpoint |
| `reverse-engineering/PROTOCOLS.md` | DP master protocol, Demonware framing, Steam/SAPIE |
| `reverse-engineering/EVIDENCE.md` | evidence ledger with CONFIRMED / STRONGLY INFERRED / UNKNOWN classes |
| `reverse-engineering/IW5_MOD.md` | `iw5-mod.exe`: standalone build, master endpoint builder, dvar inventory, Special Ops / campaign content |

## Decisions

| File | Decision |
| --- | --- |
| `decisions/ADR-0001-service-plane-separation.md` | master, Demonware, Steam/SAPIE and gameplay stay separate |
| `decisions/ADR-0002-reimplement-dp-master.md` | reimplement DP rather than reuse `master-server/` |
| `decisions/ADR-0003-external-client-configuration.md` | configure externally, never patch the binary |
| `decisions/ADR-0004-sapie-integration.md` | SAPIE is a Steam-surface sidecar, not a Demonware backend |
| `decisions/ADR-0005-fork-upstream-master-server.md` | fork upstream master-server for server work; keep the clean-room DP server as an oracle |
| `decisions/ADR-0006-configurable-open-iw5-client.md` | configurable client on an open-iw5 fork; the endpoint override is a real in-memory patch, not a fake key |
| `decisions/ADR-0007-in-memory-endpoint-override.md` | the client fork rewrites the engine's endpoint builder in memory |

## Operations

- `TESTING.md` — what is implemented, built, unit tested, integration tested, and what was never
  verified against the game.
- `../README.md` — build, usage and configuration reference for `iw5c`.
- `../tools/resolve_endpoint.py` — offline reproduction of the client's master endpoint.
- `../tools/pe_map.py` — PE sections, VA↔offset, strings, code xrefs.
- `../tools/master_endpoint_scan.py` — finds the master endpoint builder in an engine image.
- `../tools/dvar_names.py` — dumps the engine's dvar name pool.
- `../tools/check_docs.py` — documentation consistency gate (stale endpoint claims, broken index
  entries, old hashes). Run directly or via `ctest` (`docs`, `docs_selftest`).
- `../../dwstub/docs/CAPTURE_RUNBOOK.md` — bdAuth capture procedure and how to read
  `dwstub` output.
