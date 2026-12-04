# iw5-toolkit — REA-IW5 tooling and services

Tooling and service implementations for privately hosted IW5 (Call of Duty: Modern Warfare 3)
environments. Everything here is independent community work: no binary patching, no authentication
bypass, no DRM or anti-cheat circumvention, and no contact with production game services.

## Layout

| Directory | What it is | Tests |
| --- | --- | --- |
| `iw5c/` | Configuration tool for the **stock** client: INI parsing, `config_mp.cfg` + hosts rendering, `getservers` probe, endpoint resolver, documentation gate | 5/5 ctest |
| `dpmaster/` | Clean-room DP (id Tech) master server: `getservers`, `heartbeat`, `getinfo`/`infoResponse`, `getbots` | 3/3 ctest |
| `dwstub/` | Demonware-plane traffic observer and framing probe; capture-only, never a Demonware service | 3/3 ctest |

`iw5c/docs/reverse-engineering/` holds the evidence ledger, protocol notes and architecture maps.
`iw5c/docs/decisions/` holds the ADRs. `handoff.md` is the authoritative current state;
`PROJECT_STATUS.md` is the longer status report.

## Related repositories

| Repository | Branch | What it is |
| --- | --- | --- |
| [2kfi/master-server](https://github.com/2kfi/master-server) | `rea-fork` | Maintained fork of `alterware/master-server` (GPLv3) with 16 fixes and runtime server caps |
| [2kfi/open-iw5](https://github.com/2kfi/open-iw5) | `rea-client` | Configurable client fork of `SammyEnigma/open-iw5` (`iw5-client.ini`: mode, paths, dvars, commands) |

**Current focus is the client** (`2kfi/open-iw5`): its feature-by-feature status is
`docs/STATUS.md` in that repository, and the project-wide state is `handoff.md` here.

## Build and test

Each component is an independent CMake project with no third-party dependencies. C++17, POSIX
sockets (Winsock on Windows).

```bash
for c in iw5c dpmaster dwstub; do
  cmake -S $c -B build/$c -DCMAKE_BUILD_TYPE=Release
  cmake --build build/$c -j
  ctest --test-dir build/$c --output-on-failure
done
```

The documentation gate can also be run on its own:

```bash
python3 iw5c/tools/check_docs.py            # consistency checks
python3 iw5c/tools/check_docs.py --self-test
python3 iw5c/tools/resolve_endpoint.py      # prints the resolved master endpoint
```

## Evidence classes

Claims in this repository are labelled **CONFIRMED** (observed in the supplied artifact or in a
test), **STRONGLY INFERRED**, or **UNKNOWN**. The tests here are unit and loopback tests; nothing
is verified in a running game, and no production endpoint has been contacted.

## Known limitations

- The client fork is Windows-only (Win32/x86 MSVC) and has not been compiled or run in this
  environment.
- The client's master-server endpoint is compiled in (`204.216.214.159:20810`) and is not
  configurable; see `iw5c/docs/reverse-engineering/EVIDENCE.md`.
- The Demonware framing in `dwstub/` is a hypothesis, not an observed protocol.
