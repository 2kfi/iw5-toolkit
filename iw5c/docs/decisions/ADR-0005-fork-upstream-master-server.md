# ADR-0005: Fork upstream master-server for server work

Status: accepted, 2026-12-04. Partly supersedes ADR-0002.

## Context

ADR-0002 chose a clean-room DP implementation (`dpmaster/`) over reusing
`alterware/master-server`, to keep the protocol work independent and avoid inheriting an unfamiliar
codebase. The reimplementation proved the protocol and the `iw5c` probe interop, but ongoing server
work now needs features and fixes in a server that real clients already use. Upstream has defects
that matter for hosting (an empty `getservers` gets no reply at all, invalid ports are silently
truncated, a shutdown data race), and those are cheaper to fix in the upstream tree than to
reimplement one by one.

## Decision

Fork `alterware/master-server` at upstream commit `4b2a09a` into `master-server-fork/`, on branch
`rea-fork`, retaining GPLv3 and upstream submodule pins. Fix defects there and cover them with a
loopback protocol suite (`tests/integration.py`). Keep `dpmaster/` as an independent
implementation and protocol cross-check; do not merge the two.

## Consequences

- Server fixes land in the code real clients already speak, instead of diverging from it.
- The fork is GPLv3. Any distributed binary built from it carries GPLv3 obligations, unlike the
  clean-room tree, which was written to avoid that coupling.
- Upstream sync is a merge plus a submodule update plus re-running the suite; the fix table in
  `master-server-fork/docs/FORK.md` is the checklist for spotting conflicts.
- Two server codebases now exist. `dpmaster/` must not silently drift into a second
  maintained server; it is a reference and test oracle.
