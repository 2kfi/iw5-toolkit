# Testing — client (`iw5c`)

## Status legend

**Implemented** · **Built** · **Unit tested** · **Integration tested** · **Verified in game**

| Area | Status |
| --- | --- |
| Configuration parsing and validation | Implemented, built, unit tested |
| `config_mp.cfg` rendering | Implemented, built, unit tested |
| Hosts-block rendering (`official` vs `custom`) | Implemented, built, unit tested |
| DP request encoding / response decoding | Implemented, built, unit tested |
| Live `getservers` probe | Implemented, built, integration tested against `dpmaster` |
| Dvar application inside the game | Implemented as text only — **not verified in game** |
| Hosts redirection effect on `iw5-mod.exe` | Not verified (requires Windows and a local backend) |
| Master-endpoint override inside `iw5-mod.exe` | **Not possible** — value is baked in; resolved statically to `204.216.214.159:20810` |
| Master-endpoint reconstruction | Verified offline by `tools/resolve_endpoint.py` (no binary execution, no network) |
| Documentation consistency | `tools/check_docs.py` (ctest `docs`, `docs_selftest`) |

## Unit tests

```bash
cmake -S . -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
```

`test_config` — accepts a valid file, resolves defaults, rejects: unknown section, unknown key,
bad game, port 0/70000, bad mode, invalid hostname key, non-IPv4 override, dvar name with `-`,
dvar value with quotes, and a line without `=`.

`test_render` — deterministic `seta` output, `// Game:` / `// backend:` header, hosts block markers,
hosts block empty in `official` mode and when no overrides exist, explicit "No dvars configured."

`test_protocol` — request bytes (`FF FF FF FF` + command + space + data), single and multiple
entries, empty listing (`\EOT\0\0\0`), missing EOT tolerated, truncated entry rejected, non-`\`
entry rejected.

## Integration test (manual, reproducible)

`dpmaster/tests/test_integration.cpp` covers the same wire format from the server side.
For a cross-binary check:

```bash
printf '[server]\nbind=127.0.0.1\nport=20911\nlog_level=info\n' > /tmp/dpm.ini
./dpmaster/build/dpmaster --config /tmp/dpm.ini &
printf '[client]\ngame=IW5\nprotocol=1\n[master]\nhost=127.0.0.1\nport=20911\n' > /tmp/iw5c.ini
./iw5c/build/iw5c probe --config /tmp/iw5c.ini --timeout 1000
# -> master 127.0.0.1:20911 returned 0 server(s) (EOT), exit 0
```

Observed 2026-12-03: builds clean with `-Wall -Wextra -Wpedantic`; 3/3 client tests pass.

End-to-end run (empty master) -> `master 127.0.0.1:20911 returned 0 server(s) (EOT)`, exit 0.

End-to-end run with a simulated game server (heartbeat -> `getinfo` -> `infoResponse`) ->
`master 127.0.0.1:20911 returned 1 server(s) (EOT)` and `127.0.0.1:58309`, which is exactly the
port the simulated server bound. Server log confirms `registered IW5 (1): 127.0.0.1:58309 - Loopback Test`.

## Documentation consistency check

```bash
python3 tools/check_docs.py            # ctest: docs
python3 tools/check_docs.py --self-test  # ctest: docs_selftest
```

Fails on: a document that still calls the master endpoint unresolved, a required document that omits the
resolved value, an evidence row still classifying the endpoint as UNKNOWN, the old SAPIE commit,
bare `3074` without an example caveat, a docs-index entry pointing at a missing file, a handoff
without its CURRENT STATE block, a runbook that allows guessing the auth port, or a missing ADR.
`--self-test` proves the stale-claim detector fires on a known-bad line and stays silent on the
corrected and superseded forms.

## Endpoint reconstruction check

```bash
python3 tools/resolve_endpoint.py
# -> 204.216.214.159:20810
```

The script re-applies the XOR of the two 16-byte constant blobs taken from `0xa71b66d` and formats
the result with the same `%s:%hu` and port immediate. It proves the constant decode, not that the
client reaches the address at runtime; the endpoint was deliberately not contacted.

## Not tested

- No Windows/Wine runtime on this host, so the game never executed.
- No traffic to production Demonware/Steam/master servers was generated (out of scope by design).
