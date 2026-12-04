# iw5c — configurable IW5 client configuration and endpoint tool

`iw5c` makes the parts of an IW5 client that *can* be configured externally explicit, validated and
reproducible. It never patches the game binary.

It targets `iw5-mod/iw5-mod.exe` and consumes an INI file, producing:

1. a `config_mp.cfg` fragment (the game's own dvar format: `seta <name> "<value>"`),
2. a hosts-file block that redirects the Demonware service names compiled into the client,
3. a `getservers` probe against a master server, using the real DP wire format.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

No third-party dependencies. C++17, POSIX sockets (Winsock on Windows).

## Usage

```bash
# Validate a configuration
./build/iw5c check --config config/iw5-client.ini

# Render outputs
./build/iw5c render --config config/iw5-client.ini --cfg out/config_mp.cfg --hosts out/hosts.txt

# Verify a master endpoint
./build/iw5c probe --config config/iw5-client.ini --timeout 2000
```

`probe` exit codes: `0` listing received and terminated with EOT, `3` no response, `4` malformed or
unterminated listing, `2` usage/configuration error.

## Configuration

| Section / key | Meaning | Validation |
| --- | --- | --- |
| `[client] game` | Game family sent in `getservers` | one of `IW4 IW5 IW6 IW7 S1 T7` |
| `[client] protocol` | Protocol number | integer 0..65535 |
| `[master] host` | Master server host or IPv4 | resolvable hostname or dotted quad |
| `[master] port` | Master server UDP port | 1..65535 |
| `[backend] mode` | `official` leaves shipped endpoints alone; `custom` applies overrides | enum |
| `[backend.demonware] <name> = <ip>` | Redirect one compiled-in service name | hostname key, IPv4 value |
| `[dvars] <name> = <value>` | Emitted as `seta <name> "<value>"` | dvar name charset, no quotes/newlines |

Unknown keys are rejected, so a typo cannot silently do nothing.

## Scope of what this can and cannot do

- **Can**: choose the master endpoint used by tooling/integrated builds, redirect hostnames the
  client resolves at runtime, set every dvar the game exposes, and verify discovery end to end.
- **Cannot**: change an endpoint that is neither dvar-driven nor DNS-resolved. The master endpoint
  inside `iw5-mod.exe` is XOR-obfuscated and resolves statically to **`204.216.214.159:20810`**
  (`docs/reverse-engineering/FUNCTION_MAP.md`, reproducible with `tools/resolve_endpoint.py`), and
  the builder uses a literal port rather than `net_masterServerPort`. Because that value is baked
  in, it cannot be retargeted from configuration; `iw5c` documents it instead of pretending to
  override it, and its own default stays on `127.0.0.1:20810`.

## Documentation

- `docs/reverse-engineering/` — inventory, architecture, function map, network map, protocols, evidence
- `docs/decisions/` — architecture decision records
- `docs/TESTING.md` — what was tested and how
