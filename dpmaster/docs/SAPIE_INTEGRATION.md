# SAPIE integration strategy

Assessed from `https://github.com/2kfi/SAPIE`, cloned 2026-12-03 at
`d4013b4c91faa220d14ec466e46286bf3c9abade` ("docs: record renamed 0.5 release and AppImage check",
2026-11-22).

## What SAPIE is

A non-commercial **Steam API replacement**:

- ships `steam_api` shim libraries plus a launcher that installs one for the game;
- the server is Go (`server/cmd/sapie-server/main.go`), default game protocol **TCP 47584**;
- protocol is 4-byte big-endian length + `sapie.Frame` protobuf (`proto/sapie.proto`), 1 MiB cap,
  `LoginRequest` first, then session-token binding;
- surfaces cover friends/presence/lobbies/invites, achievements and stats, remote storage, P2P
  signalling with relay fallback, and matchmaking / game-server interfaces.

## What SAPIE is not

- It is **not** a Demonware replacement. Its protocol, authentication and data model are its own.
- It has **no plugin/addon API**: one server binary, no extension registry, and a repository-wide
  search for plugin/extension points finds only planning notes and third-party notices. No addon
  was invented; any SAPIE-side change would require a maintained fork.

## How it fits an IW5 environment

```
iw5-mod.exe
 |- Steam API (dynamic steam_api.dll) --> SAPIE shim --> SAPIE server :47584   [supported]
 |- Demonware auth/lobby/STUN --------> compiled-in client --> (no backend)   [separate plane]
 |- Server discovery (master) --------> dpmaster :20810                      [this project]
```

| Option | Verdict |
| --- | --- |
| A. Steam surface via SAPIE's shim | **Recommended.** Unpack a SAPIE release, run `./sapie-server`, use its launcher to install the matching `steam_api` variant and write `sapie_server.txt` / `steam_appid.txt`. Enable registration once with `--allow-register`, create accounts, restart without it. |
| B. Route Demonware hostnames to a local service | Only meaningful once a Demonware service exists. `iw5c` already renders the hosts block for the compiled-in names. Not implemented. |
| C. Extend SAPIE with a Demonware module | Rejected: no extension point, and it couples unrelated protocols (ADR-0004). |
| D. Bridge SAPIE protobuf to Demonware framing | Rejected: Demonware field semantics for iw5-mod are UNKNOWN; a bridge would be speculative. |

## Deployment checklist

1. Run `dpmaster` on a controlled host; point `iw5c` `[master]` at it and verify with `probe`.
2. Run `sapie-server`; register accounts once with `--allow-register`.
3. Use the SAPIE launcher on the game installation so the shim and `sapie_server.txt` are in place.
4. Set `[backend] mode = official` in the client INI only if the Steam surface should keep using the
   shipped endpoints untouched.

## Known gaps

- Demonware-dependent features (online profile, Demonware matchmaking, STUN-assisted NAT traversal)
  will not work without a Demonware implementation. This is a service gap, not a SAPIE setting.
- SAPIE's UI and admin API are plain HTTP on a LAN by default; keep it on a trusted network.
