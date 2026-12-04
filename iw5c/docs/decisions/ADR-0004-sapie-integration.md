# ADR-0004 — SAPIE integration is a Steam-surface sidecar, not a Demonware backend

Status: accepted (2026-12-03)

## Context

SAPIE (`2kfi/SAPIE`, cloned HEAD `d4013b4c…` at 2026-12-03) is a non-commercial Steam API
replacement: it ships `steam_api` shim libraries, a launcher, a Go server and a binary protobuf
protocol on TCP 47584. Its surface list includes `ISteamMatchmakingServers`, `ISteamGameServer`,
`ISteamUserStats`, `ISteamRemoteStorage`, friends, lobbies and P2P signalling.

`iw5-mod.exe` loads `steam_api.dll` dynamically, so that surface is replaceable at the DLL
boundary. Its Demonware stack is a separate, compiled-in client with its own TCP/UDP protocol and
its own hostnames.

SAPIE has no plugin or addon API: the server is a single `cmd/sapie-server` binary, and a search
for plugin/extension points finds only planning text and third-party notices.

## Decision

1. SAPIE may replace the Steam surface. This is supported by deploying SAPIE as documented
   (`--port 47584`, launcher writes `sapie_server.txt` and `steam_appid.txt`).
2. Demonware is **not** routed through SAPIE and no bridge between SAPIE protobuf and Demonware
   framing is built. Doing so would require Demonware wire semantics that are UNKNOWN.
3. If a Demonware backend is ever built, it must be a separate sidecar reachable through the
   hosts-file overrides in this repo, with its own protocol module.
4. Because there is no SAPIE plugin API, no addon is invented. Any future SAPIE-side change would
   be a maintained fork, documented as such.

## Consequences

- The IW5 environment can be run with SAPIE for Steam-facing features while discovery uses
  `dpmaster`.
- Demonware-dependent features remain non-functional until a Demonware service exists; this is
  stated rather than papered over.
- The two integration paths evolve independently.
