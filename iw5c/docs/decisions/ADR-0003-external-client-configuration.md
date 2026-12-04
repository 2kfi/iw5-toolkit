# ADR-0003 — Configure the client externally; do not patch the binary

Status: accepted (2026-12-03)

## Context

`iw5-mod.exe` already has a configuration system (dvar console, `exec`, `config.cfg` /
`config_mp.cfg`, GSC scripts). Its master endpoint is assembled from obfuscated constants
(`0xa71b66d`) and its Demonware service names are string literals. Binary patching would produce
an unverifiable artifact on this host (no Windows runtime) and would couple the project to one
build hash.

## Decision

Ship a configuration tool (`iw5c`) that:
1. validates a documented INI file,
2. renders a `config_mp.cfg` dvar fragment using the game's own `seta` syntax,
3. renders a hosts-file block that redirects the known Demonware service names to locally hosted
   addresses,
4. probes a configured master endpoint with a real `getservers` request.

No bytes of the original executable are modified, and `official` mode leaves the shipped
endpoints untouched.

## Consequences

- Everything is reversible and auditable; the same binary keeps working against official services.
- Config validation rejects unknown keys, bad ports, non-IPv4 override targets and unsafe dvar
  values, so mistakes surface before the game runs.
- The shipped master endpoint is now known (`204.216.214.159:20810`, resolved from `0xa71b66d`);
  it is documented rather than hardcoded into the tool, because it is a third-party address and a
  configurable client must not silently contact it. `iw5c` keeps `127.0.0.1:20810` as its default
  so every run is local unless the operator says otherwise.
- A dvar or hosts entry alone cannot redirect an endpoint that is not resolved through DNS or
  configured by dvar; the master endpoint is baked into the exe and is not narrowed by
  `net_masterServerPort` (STRONGLY INFERRED), so discovery cannot be retargeted externally.
