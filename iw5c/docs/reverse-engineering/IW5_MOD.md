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

**CONFIRMED** — `campaign` and `so_campaign` are present, and `maps/_specialops*` are the map
prefixes. `raid` and `so_coop` do not occur; the co-op gametype in this build is `so_survival`.

**UNKNOWN** — how the engine mounts the DLC content at runtime. The candidate mechanisms visible in
the strings are the `dlc` folder next to the game data, the `party_*_dlc_search_timer` family and
`ui_showDLCMaps`. Nothing here has been observed running.

## 5. What a modded build gets wrong

| Symptom | Evidence | Where it belongs |
| --- | --- | --- |
| Master endpoint is baked into the client | `0xa71b66d` builds `204.216.214.159:20810`; `net_masterServerPort` ignored | client-side override or a local master on that address |
| The client cannot be pointed at a private master | no dvar or config path exists upstream | fixed in `2kfi/open-iw5` with `[master] endpoint` |
| The Steam master-server interface is a stub | `steam::master_server_updater` returns 0 masters and stores nothing | the interface has to hold a master address for the dedicated server to register itself |
| The client still needs `iw5mp_server.exe` | open-iw5 rebuilds the engine from that file plus a delta | a standalone build (as `iw5-mod.exe` appears to be) removes the dependency |

## 6. Open questions

1. Does the engine read the `dlc` folder from `fs_basepath`, and what exactly does a DLC pack need
   to contain for `so_survival` and the campaign to appear?
2. Does `specialops` need to be set before the filesystem initializes (like `fs_game`), or can it
   be a queued `seta`?
3. Does the in-game console (`Sys_ShowConsole`, already called by open-iw5) expose `connect` in the
   SP build, and is the LAN path the same as in MP?
4. Which Steam interface does the retail engine use for the server browser, and does SAPIE's
   `steam_api.dll` cover it?

## 7. Tools

| Tool | What it does |
| --- | --- |
| `iw5c/tools/pe_map.py` | PE sections, VA↔offset, strings, code xrefs, direct calls |
| `iw5c/tools/master_endpoint_scan.py` | finds the master endpoint builder in a PE file |
| `iw5c/tools/dvar_names.py` | dumps the dvar name pool |
