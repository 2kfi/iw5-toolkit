# ADR-0001 — Keep the service planes separate

Status: accepted (2026-12-03)

## Context

The client talks to at least four different things: a DP master server, Demonware, the Steam API,
and game servers. Documentation and tooling in the wild frequently conflate them; the supplied
master server README explicitly says it implements the DP (id Tech) protocol, and SAPIE explicitly
implements the Steam API surface. Evidence in `../reverse-engineering/NETWORK_MAP.md` confirms four
distinct transports and peers.

## Decision

Treat discovery (DP master), backend (Demonware), platform (Steam/SAPIE) and gameplay as four
separate concerns. No component in these deliverables implements or emulates another plane's
protocol, and no plane's endpoint configuration implies another plane's.

## Consequences

- `dpmaster` is a discovery service only; it is not advertised as a Demonware replacement.
- SAPIE integration is scoped to the Steam surface.
- Configuration keys are namespaced by plane (`[master]`, `[backend.demonware]`, `[dvars]`).
- A future Demonware implementation can be added as a new service without touching discovery.
