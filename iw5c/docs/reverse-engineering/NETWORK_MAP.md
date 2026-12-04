# Network map

Only entries backed by evidence are listed. Nothing here is a guess presented as fact.

## A. Master server (server discovery)

| Property | Value | Evidence |
| --- | --- | --- |
| Transport | UDP | `master-server/src/network/socket` (SOCK_DGRAM), Dockerfile `-p 20810:20810/udp` |
| Default port | 20810 | `master-server/src/main.cpp` |
| Client usage | Query for server lists and for the bot-name list | strings `Failed to get the master server`, `getbots`, `getbotsResponse`, `Got %zu names from the master server` |
| Client endpoint | `204.216.214.159:20810` | `0xa71b66d`: XOR of two 16-byte constants + `va("%s:%hu", host, 0x514a)`; reproduced by `iw5c/tools/resolve_endpoint.py` |
| Local listen port dvar | `net_masterServerPort` | string in both `iw5-mod.exe` and `iw5mp_server.exe`; engine refuses `net_port == net_masterServerPort`. The endpoint builder uses the literal 20810 and does not read this dvar (STRONGLY INFERRED) |

## B. Demonware (game backend)

| Property | Value | Evidence |
| --- | --- | --- |
| Transports | TCP (service connections) and UDP (STUN) | `open-iw5/src/game/demonware`, `src/module/dw.cpp` socket hooks |
| Auth hostname | `mw3-pc-auth.prod.demonware.net` | string `0xa592014` in `iw5-mod.exe` |
| Lobby hostname | `mw3-pc-lobby.prod.demonware.net` | string in `iw5-mod.exe` |
| STUN hostnames | `mw3-stun.{us,eu}.demonware.net`, `stun.{us,eu,jp,au}.demonware.net` | strings in `iw5-mod.exe` |
| Ports | **UNKNOWN** | not present as literals; service selection is by name hash, port comes from resolution/runtime |
| Services referenced by RTTI | `bdLSGHello`, `bdStorage`, `bdDediAuth`, `bdDediRSAAuth`, `bdSteamAuth`, `bdAnticheat`, `bdDML`, `bdGroup`, `bdMatchMaking`, `bdRelayService`, `bdTitleUtilities` | MSVC RTTI names in `.cld`/`.clr` |
| Direction | Client → Demonware (outbound only observed) | service/server classes are client-side |

## C. Steam

| Property | Value | Evidence |
| --- | --- | --- |
| Library | `steam_api.dll`, loaded dynamically | import table has `LoadLibrary*`/`GetProcAddress`, no `steam_api` import; string present |
| Interfaces referenced | `SteamApps`, `SteamUser`, `SteamFriends`, `SteamUserStats`, `SteamMatchmaking`, `SteamMatchmakingServers`, `SteamNetworking`, `SteamRemoteStorage`, `SteamUtils`, `SteamGameServer`, **`SteamMasterServerUpdater`** | strings in `iw5-mod.exe` |
| App IDs | 42680 (SP), 42690 (MP) | strings |
| Transport | in-process API calls; no network protocol of its own visible | API is a DLL boundary |

## D. Gameplay / dedicated server

| Property | Value | Evidence |
| --- | --- | --- |
| Transport | UDP | engine; `net_port` dvar |
| Dedicated server | `iw5mp_server.exe`; has `net_masterServerPort`, `steam`, `getinfo` | strings |
| Discovery handshake | Master sends `getinfo <challenge>`; server answers `infoResponse <infostring>`; server sends `heartbeat` | `master-server/src/services/*`, confirmed by the loopback integration test |

## Ports summary

| Port | Service | Status |
| --- | --- | --- |
| 20810/udp | DP master server | CONFIRMED (default, configurable) |
| 47584/tcp | SAPIE game protocol (Steam shim backend) | CONFIRMED from SAPIE docs; unrelated to Demonware |
| 28960/udp | Typical IW5 game server port | convention only, not a protocol constant |
