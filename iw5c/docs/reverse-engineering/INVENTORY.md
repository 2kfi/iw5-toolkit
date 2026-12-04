# Inventory

Scope: the working tree `REA-IW5/`. All observations date from 2026-12-03.

## Targets

| Path | Type | Size | sha256 | Role |
| --- | --- | --- | --- | --- |
| `iw5-mod/iw5-mod.exe` | PE32, i386, GUI | 6,488,576 | `f7d93430f59d281cf129b36b90044c63522cf6e2c0eeb2991b5d0dad42b61fda` | Primary client under analysis (AlterWare iw5-mod) |
| `iw5-mod/iw5mp_server.exe` | PE32, i386, GUI | 4,077,480 | not hashed this session | Stock MW3 dedicated server |
| `master-server/**` | C++17 sources, GPLv3 | 2.8 MB | n/a | Reference implementation of the DP master server |
| `open-iw5/**` | C++17 sources, GPLv3 | 21 MB | n/a | Reference open client with a Demonware stack |
| `iw5-mod/raw/**` | 4 `.gsc` scripts | small | n/a | Game script assets |

## `iw5-mod.exe` PE facts

- Image base `0x400000`, 6 sections, entry point RVA/VA `0xa360000`.
- Sections (RVA, virtual size, raw size):

| Section | RVA | Virtual size | Raw size |
| --- | --- | --- | --- |
| `.payload` | `0x1000` | 167,772,160 | **0** (uninitialised) |
| `.fptable` | `0xa401000` | 128 | 1,024 |
| `.cld` | `0xa402000` | 1,624,552 | 120,832 |
| `.clr` | `0xa58f000` | 1,372,184 | 1,372,672 |
| `.main` | `0xa6df000` | 1,096,796 | 1,097,216 |
| `.rsrc` | `0xa7eb000` | 3,896,208 | 3,896,320 |

`.payload` is reserved but not present on disk: engine data is materialised at runtime, so
static strings and code there are not directly readable in the file image.

- Import table: 10 DLLs / 223 imports, `imphash` (pefile) `724e43924aab594c3bf713576f9e3323`.
  KERNEL32, USER32, ADVAPI32, SHELL32, ole32, OLEAUT32, CRYPT32, dbghelp, **WS2_32**, bcrypt.
- No `steam_api.dll` in the import table; `LoadLibraryA/W` + `GetProcAddress` are imported and the
  string `steam_api.dll` is present, so Steam is loaded dynamically.
- Notable imports supporting later findings: `CryptProtectData`, `GetAdaptersInfo`-style adapter
  access is not imported (NLA path is used through `GetAdaptersInfo` only if statically linked),
  `GetVolumeInformationA`, `GetCurrentHwProfileA`, `MiniDumpWriteDump`, `Reg*`.

## Client strings relevant to networking

Extracted with `strings -n 5` (54,316 lines). Relevant hits:

- `mw3-pc-auth.prod.demonware.net` (VA `0xa592014`)
- `mw3-pc-lobby.prod.demonware.net`
- `mw3-stun.us.demonware.net`, `mw3-stun.eu.demonware.net`, `stun.us/eu/jp/au.demonware.net`
- `Failed to get the master server` (VA `0xa5a4020`, referenced from `.main` at `0xa72715e`)
- `Got %zu names from the master server` (VA `0xa5a4074`, referenced at `0xa7271b9`)
- `getbots`, `getbotsResponse`, `Getting bots...`
- `net_masterServerPort` (VA `0xa5a1318`; no direct absolute reference found in `.main`)
- `config.cfg`, `config_mp.cfg`
- `https://github.com/alterware/iw5-mod`

Not present as plaintext anywhere in the file (case-insensitive byte search):

- `alterware.dev`, `master.alterware`, `master.iw5`, `iw5.alterware`
- any IPv4 literal that could be a master server (only ASN.1/oid-shaped numbers appear)

## Source trees

- `master-server/` — GPLv3, `src/` 105 C++ files, premake5 build, Dockerfile. Implements the
  DP Master Server protocol over UDP (11 command/periodic services).
- `open-iw5/` — GPLv3, `src/game/demonware/` contains a complete reference Demonware client stack
  (bit/byte buffers, `service_server`, `stun_server`, 7 service modules) plus a Steam shim.
- Both are clean checkouts of upstream `master` branches; no local modifications in this tree
  (verified: `server_list` still uses `network_list<game_server, 25>`).
