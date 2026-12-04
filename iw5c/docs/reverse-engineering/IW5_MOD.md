# iw5-mod.exe — reverse engineering notes

Updated 2026-12-04. Every statement is labelled **CONFIRMED** (observed in the artifact or in a
test), **STRONGLY INFERRED** or **UNKNOWN**.

## 1. Identity

| Property | Value |
| --- | --- |
| File | `iw5-mod/iw5-mod.exe` |
| SHA-256 | `f7d93430f59d281cf129b36b90044c63522cf6e2c0eeb2891b5d0dad42b61fda` |
| Format | PE32, i386, GUI, 6 sections, image base `0x400000`, `SizeOfImage` `0xa7a3000` |
| Sections | `.payload` (RW, `0xa000000`, empty on disk), `.fptable`, `.cld` (RW), `.clr` (R), `.main` (RX), `.rsrc` |

Section names, the `/base:0x400000` layout and the `.payload` reservation match open-iw5's own
linker setup (`src/std_include.cpp` merges `.data`→`.cld`, `.rdata`→`.clr`, `.text`→`.main`).

**CONFIRMED** — the file contains open-iw5's own strings and code: `Unable to load
iw5mp_server.exe`, `Your iw5mp_server.exe is incompatible with this client.`, `Failed to initialize
MinHook`, and it imports `WS2_32.dll`, `dbghelp.dll`, `CRYPT32.dll` and `bcrypt.dll`.

**CONFIRMED** — the file also contains the *engine*: `Failed to get the master server`, the
`so_*` script namespace, `campaign`, `specialops`, `Deathmatch` and a full dvar name pool.

So `iw5-mod.exe` is an open-iw5-style executable with the engine image present in its own
sections instead of being copied into `.payload` at runtime. That is the shape a **standalone**
client needs: no `iw5mp_server.exe` next to it.

## 2. Master-server endpoint

**CONFIRMED** — the endpoint is built in `.main` at `0xa71b66d`:

```
a71b693  movl $0x62517f79,-0x28(%ebp)     ; blob A
a71b69a  movl $0x17635cf8,-0x24(%ebp)
a71b6ad  movl $0x01a8c73e,-0x28(%ebp)
a71b6b4  movl $0xd6383dbe,-0x24(%ebp)
a71b6c7  movl $0x4c654f4b,-0x28(%ebp)     ; blob B
a71b6ce  movl $0x39556dca,-0x24(%ebp)
a71b6de  movl $0x2f9cf60c,-0x28(%ebp)
a71b6e6  movl $0xd601088f,-0x24(%ebp)
a71b6f6  movaps -0x20(%ebp),%xmm1         ; A
a71b6fa  mov    0xa41f9a4,%esi             ; address parser slot
a71b706  push   $0x514a                    ; 20810
a71b70e  xorps  -0x40(%ebp),%xmm1          ; A ^ B
a71b713  push   $0xa5968d8                 ; "%s:%hu"
a71b71c  call   0xa75a585                  ; va()
a71b725  call   *%esi                      ; address parser
```

`A ^ B` is the ASCII text `204.216.214.159`, so the engine resolves `204.216.214.159:20810`.

**CONFIRMED** — `net_masterServerPort` exists in the dvar name pool (`0x0a5a1318`) but no code
references the string, and the builder uses the literal `0x514a`. The dvar cannot redirect the
lookup.

**CONFIRMED** — the clean dedicated server `iw5mp_server.exe` has no such builder: it contains no
`"%s:%hu"` string and no baked endpoint. It takes the master address from the Steam
master-server interface (`net_masterServerPort` is used there, together with the "Steam Master
Servers found (%d)" messages).

**CONFIRMED** — the builder can be found without hardcoding an address. `iw5c/tools/master_endpoint_scan.py`
and the client's `src/utils/master_endpoint.cpp` look for the eight `movl $imm32` immediates whose
XOR is a dotted quad, then for the `push $port` and the `"%s:%hu"` push that follow. On the
supplied binary:

```
$ python3 iw5c/tools/master_endpoint_scan.py ../iw5-mod/iw5-mod.exe
iw5-mod.exe: master endpoint builder in .main
  function VA          : 0x0a71b693
  baked endpoint       : 204.216.214.159:20810
  format string        : '%s:%hu' at 0x0a5968d8
  port immediate VA    : 0x0a71b707
```

### How to override it

| Approach | Needs | Notes |
| --- | --- | --- |
| Own `204.216.214.159` locally | nothing in the client | `ip addr add 204.216.214.159/32 dev lo` (Linux) or a loopback address on Windows; the client keeps talking to the address it expects |
| Patch the builder in memory | the client fork | rewrite blob B so `A ^ B` is the wanted IP and replace the port literal; implemented in `2kfi/open-iw5` as `[master] endpoint` |
| Patch the shipped file | a modified game file | not done here; the in-memory patch has the same effect |

The in-memory patch is what the client fork implements, because it is reversible, needs no
filesystem tricks and works on any engine build that uses the same construction.

## 3. Dvar inventory

**CONFIRMED** — the engine keeps its dvar names in a pointer table at `0x0a402288..0x0a404778`
(2364 names). `iw5c/tools/dvar_names.py` extracts them.

Names relevant to this project:

| Name | Note |
| --- | --- |
| `net_masterServerPort` | registered, but no code reference: the endpoint is not dvar-driven |
| `specialops` | Special Ops mode switch |
| `so_survival` | the Special Ops co-op gametype (71 string hits in the binary) |
| `so_campaign` | Special Ops campaign script namespace |
| `ui_showDLCMaps` | DLC map visibility |
| `resetdlcsearchtimer`, `party_initial_dlc_search_timer`, `party_resume_dlc_search_timer` | DLC content discovery timers |
| `party_dlc_only_intended_mappacks` | DLC pack filtering |
| `commerce_free_dlc_version`, `commerce_missing_dlc_version` | DLC version checks |
| `use_weighted_dlc_exactmatch_pass` | DLC match weighting |

## 4. Special Ops and campaign content

**CONFIRMED** — the binary contains the Special Ops script namespace: `so_achievement_init`,
`so_body_player_*` (ranger, seal, sas, woodland, …), `so_c4_array`, `so_campaign`,
`so_survival`, plus `maps/_specialops`, `maps/_specialops_code` and
`maps/_specialops_battlechatter`.

**CONFIRMED** — the asset roots of the Special Ops co-op gametype are present:
`maps/_so_survival`, `maps/_so_survival_code`, `maps/_so_survival_ai`, `maps/_so_survival_perks`,
`maps/_so_survival_loot`, `maps/_so_survival_armory`, `maps/_so_survival_challenge`,
`maps/_so_survival_dialog`, plus per-map precache entries
`so_survival_mp_{alpha,paris,bootleg,bravo,carbon,dome,exchange,hardhat,interchange,lambeth,
mogadishu,plaza2,radar,seatown,underground,village,italy,park}_precache`.

**CONFIRMED** — the gametype is selected with the **client dvar `g_gametype`** (string, pool slot
`0xa4022dc`, code xrefs `0xa71c881` and `0xa71d68d`). The dedicated server uses `gametype`
instead, and there is no `so_gametype` dvar in either binary.

**UNKNOWN** — how the engine mounts the DLC content at runtime. The candidate mechanisms visible in
the strings are the `dlc` folder next to the game data, the `party_*_dlc_search_timer` family and
`ui_showDLCMaps`. Nothing here has been observed running.

### DLC mounting is a server-side mechanism

**CONFIRMED** — the dedicated server has a full DLC zone machinery that the client does **not**
have:

| String | Server VA | Xref |
| --- | --- | --- |
| `zone\dlc\` | `0x780780` | `0x539374` |
| `zone\%s\` (base zone, selected by `fs_game`) | `0x78078c` | `0x539384` |
| `DLC_%d` | `0x77f750` | `0x52f567` |
| `.sdm` (DLC manifest) | `0x77f764` | `0x52f164` |
| `DLC verification failed. '%s' size mismatch %d vs %d` | `0x77f8b0` | – |
| `DLC verification failed. '%s' crc mismatch expected(%lld) vs actual(%lld)` | `0x77f8e8` | – |

The server resolves a `<base>%d.sdm` manifest against a map-pack table at `0x7662c0`
(`mp_bootleg`, `mp_bravo`, `mp_carbon`, … `mp_terminal_cls` with DLC masks), then size- and
CRC-checks every file below `zone\dlc\`.

**CONFIRMED** — the client image contains none of those literals. Its content paths are fastfile
formats only: `%s\%s%s.ff` (`0xa596508`, xref `0xa7161fd`) and `%s\%s\%s.ff` (`0xa596514`, xref
`0xa7161ad`), composed from `fs_basepath` and `fs_game`.

Consequence: in the client, DLC content has to be present in the normal file-system tree
(`<fs_basepath>\<fs_game>\...`), not in a separate DLC zone. That is why `[paths]` is the lever for
Special Ops content.

## 4a. Console and LAN in the SP build

**CONFIRMED** — the SP build has the developer console (`console_sp.log` xref `0xa715730`,
`console_mp.log` xref `0xa71572b`, the `con_*` dvars, and the hint string *"press shift+tilde to
open full console"* at `0xa596678`). There is **no** `Sys_ShowConsole` symbol in either binary, so
the console must not be looked up by that name. open-iw5 opens it by engine address
(`Sys_ShowConsole` at `0x470AF0` for SP and `0x5CF590` for MP in the retail images).

**CONFIRMED** — the SP build **does** have a console `connect` command. The earlier conclusion that
it did not was an artefact of searching for plaintext strings: the command names live in the
engine's name pool, not next to the handlers.

| Item | Value |
| --- | --- |
| `connect` name | pool slot `0xa4038d8` (the same slot family as `disconnect` at `0xa403a1c`) |
| `connect <ip> [port]` handler | VA `0xa6fc76b` in this build |
| Address parser | engine VA `0x55ca40`, reached through the slot at `0xa41f9a4` (written at `0xa6ee1c8`) |
| Parser signature | `bool Parse(const char* str, netadr_t* out)`; `netadr_t` = `{int type; uint8 ip[4]; uint16 port;}` with the port in network order |
| Engine socket connect | through the slot `0xa41fc60` (engine `0x5503d0`) |
| Failure message | `I don't understand the address %s` (`0xa5916d4`) |

The handler reads its arguments from the engine's command argument frame (`0xa41fad8`), parses the
address with the engine parser and starts the connection. A second path (`0xa71c5c3`) connects by
address string, and a third (`0xa71c69c`) takes a prepared 24-byte address block.

**CONFIRMED** — the dedicated server has its own `connect` command (dispatch at `0x4fe0be`, handler
at `0x4fe4c0`, default port 20540). None of those addresses exist in the client file: the client's
game-connect code lives in the runtime engine image.

**CONFIRMED** — LAN-relevant dvars that do exist in the client: `net_port` (`0xa404450`), `net_ip`
(`0xa402d48`), `net_queryPort` (`0xa402e7c`), `sv_maxclients` (`0xa4038a0`),
`sv_allowClientConsole` (`0xa4035f0`), `cl_connectionAttempts` (`0xa402a28`),
`cl_connectTimeout` (`0xa403144`), `net_socks*` for a proxy. There is no `net_maxclients`, `sv_lan`
or `dedicated` dvar in the client.

**CONFIRMED** — the Steam/party path exists in the client: `CL_CoOpSendConnectRequest`
(`0xa591690`, wrapper `0xa6fc81f` tail-jumping to engine `0x41a000`).

**UNKNOWN** — whether Special Ops co-op can be joined over a LAN address, and whether the peer-info
path yields a playable session. Both need a runtime test with two clients.

## 4b. Build shape of `iw5-mod.exe`

**CONFIRMED** — the file embeds an open-iw5-style loader that loads `iw5mp_server.exe`
(xref `0xa6f1b9a`), compares it against the hard-coded SHA-256
`F271C305117B79242E254E9F64BD5AA2993CAC8E57975243EBd44CD576418D20` (compare at `0xa6f1be4`) and
applies an embedded binary delta (`XVER2`/`XDELTA3` in RCDATA 306/307/308) to rebuild the client
image inside the 160 MB `.payload` region.

**CONFIRMED** — the file also contains a *client* engine image statically (client `.rdata` in
`.clr`, executable code in `.main`, the client name pool in `.cld`): 40 sampled 32-byte windows of
the server's `.text` are 0/40 present in `iw5-mod.exe`.

**UNKNOWN** — whether the standalone startup path uses the loader (and therefore needs
`iw5mp_server.exe` next to the client) or boots the embedded client image directly. The loader is
only reached through an indirect call, so this needs a runtime trace.

## 5. What a modded build gets wrong

| Symptom | Evidence | Where it belongs |
| --- | --- | --- |
| Master endpoint is baked into the client | `0xa71b66d` builds `204.216.214.159:20810`; `net_masterServerPort` ignored | client-side override or a local master on that address |
| The client cannot be pointed at a private master | no dvar or config path exists upstream | fixed in `2kfi/open-iw5` with `[master] endpoint` |
| The Steam master-server interface is a stub | `steam::master_server_updater` returns 0 masters and stores nothing | the interface has to hold a master address for the dedicated server to register itself |
| The client still needs `iw5mp_server.exe` | open-iw5 rebuilds the engine from that file plus a delta | a standalone build (as `iw5-mod.exe` appears to be) removes the dependency |

## 6. Open questions

1. How does the client mount Special Ops content at runtime? The client has no `zone\dlc\` + `.sdm`
   machinery (the server does), so the content most likely has to be in the `fs_basepath`/`fs_game`
   tree — needs a runtime check.
2. Does `specialops` need to be set before the filesystem initializes (like `fs_game`), or can it
   be a queued `seta`?
3. Does the console `connect` command work in singleplayer, and can a Special Ops co-op session be
   joined over a LAN address, or is the Steam/party path the only one?
4. Does the standalone startup path of `iw5-mod.exe` use the `iw5mp_server.exe` loader, or does it
   boot the embedded client image directly?

## 7. Tools

| Tool | What it does |
| --- | --- |
| `iw5c/tools/pe_map.py` | PE sections, VA↔offset, strings, code xrefs, direct calls |
| `iw5c/tools/master_endpoint_scan.py` | finds the master endpoint builder in a PE file |
| `iw5c/tools/dvar_names.py` | dumps the dvar name pool |
