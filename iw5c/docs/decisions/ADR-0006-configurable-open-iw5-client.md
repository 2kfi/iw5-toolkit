# ADR-0006: Configurable client on a fork of open-iw5

Status: accepted, 2026-12-04. Extends ADR-0003.

## Context

ADR-0003 kept the client unmodified and configured it externally: generate `config_mp.cfg`, add a
hosts block, probe the master. That remains the only description of the *stock* client that can be
verified without a Windows runtime. It does not satisfy the goal of a client that starts in a
chosen mode with chosen dvars, and it cannot change the baked-in master endpoint at all.

open-iw5 already loads the MW3 dedicated server binaries in memory, patches the engine, and gives
modules access to dvars and the command buffer. It is the natural base for a configurable client,
but its startup is launcher-driven and has no configuration file.

## Decision

Fork open-iw5 into `open-iw5-fork/` on branch `rea-client` (published as
[2kfi/open-iw5](https://github.com/2kfi/open-iw5)) and add a startup configuration layer:

- an INI file (`iw5-client.ini`, or `-config=<path>`) parsed by a Windows-free parser,
- `[client] mode` to skip the launcher,
- `[dvars]` and `[commands]` queued into the engine command buffer after modules load,
- portable parser tests and an optional Windows test project.

Do not add a master-endpoint override *to the stock client*. The endpoint is built as an IP literal
in the stock engine (`0xa71b66d`), and `net_masterServerPort` is not consumed there; a config key
would imply a capability that does not exist. ADR-0007 adds the override to the fork, where the
builder can be rewritten in memory.

## Consequences

- The client gets a repeatable, file-based startup path without touching the engine binary.
- The configuration is verified only at the parser level. The client is Windows/MSVC-only and no
  Windows runtime exists in this workspace, so mode selection and command application are
  unverified in game. The feature-by-feature status is tracked in `2kfi/open-iw5` →
  `docs/STATUS.md`.
- This fork is a second client tree alongside `iw5c/` (the external configuration tool). They
  answer different needs: `iw5c/` configures the stock client, the fork is a rebuilt client.
- The endpoint problem stays where the evidence puts it: server-side, not a client setting.
