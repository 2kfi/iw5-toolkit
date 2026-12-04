# ADR-0002 — Reimplement the DP master protocol instead of reusing `master-server/`

Status: accepted (2026-12-03)

## Context

`master-server/` is a working GPLv3 implementation, 105 files, premake5 + clang + libtomcrypt,
zlib, GSL and rapidjson. It builds the AlterWare fleet's behaviour, including assets we do not
need (kill lists, statistics web output, bot-name list). Reusing it would drag in a large
dependency set, its build system is unavailable here (no premake5), and its protocol is fully
specified by its own sources.

## Decision

Implement the protocol independently in `dpmaster/` in plain C++17 with no third-party
dependencies, using `master-server/` strictly as a specification and behavioural oracle.

## Consequences

- Small, auditable surface; builds with the system compiler; tests run in under a second.
- Behaviour is reproduced where the client needs it (`getservers`, `heartbeat`, `infoResponse`,
  `getinfo`, `getbots`) and the AlterWare-only extensions are omitted.
- The per-IP/per-game limits that motivated the original workspace changes are configuration
  values here (`limits.max_servers_per_ip`, `limits.max_servers_per_game`, `0` = unlimited)
  rather than compile-time constants.
- Divergence risk is contained: protocol conformance is pinned by unit + loopback tests.
