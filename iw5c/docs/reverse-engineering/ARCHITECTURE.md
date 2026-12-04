# Architecture

## The four planes

The client under analysis participates in four independent planes. They must not be merged.

| Plane | Peer | Transport | Established by |
| --- | --- | --- | --- |
| A. Server discovery | Master server `204.216.214.159:20810` | UDP, DP (id Tech) | `master-server/` source; endpoint resolved from `0xa71b66d` (XOR + `%s:%hu`); client strings `Failed to get the master server`, `getbots`, `Got %zu names from the master server` |
| B. Game backend | Demonware (auth, lobby, STUN, storage, matchmaking) | TCP + UDP | Demonware RTTI classes and service names compiled into `iw5-mod.exe`; `open-iw5` reference implementation |
| C. Platform API | Steam (`steam_api.dll`, loaded dynamically) | in-process | dynamic load strings, `SteamMasterServerUpdater`, appids 42680/42690 |
| D. Gameplay | Dedicated server / peers | UDP | engine payload; `iw5mp_server.exe` |

`master-server/` is **not** a Demonware service. SAPIE is a **Steam API** replacement and has its
own binary protobuf protocol on TCP; it is **not** a Demonware service either.

## Component map

```
                       +----------------------+
   A. discovery  UDP   |  dpmaster (this repo)|   implemented in dpmaster/
   client  <---------->|  DP master protocol  |
                       +----------------------+

                       +----------------------+
   B. backend    TCP   |  Demonware services  |   external; only the client side is known.
   client  <---------->|  hostnames in client |   Not reimplemented (see ADR-0001/0004).
                       +----------------------+

   C. platform         +----------------------+
   client  <---------->|  steam_api.dll shim  |   SAPIE can supply this for the *Steam* surface.
     (in-process)      +----------------------+

                       +----------------------+
   D. gameplay   UDP   |  dedicated server    |   iw5mp_server.exe / hosted servers
   client  <---------->|                      |
                       +----------------------+
```

## Where the deliverables sit

- `iw5c/` — client-side, external configuration and introspection only:
  INI → validated configuration → `config_mp.cfg` dvars + hosts-file redirect block;
  plus a `probe` command that speaks plane A directly to verify a master endpoint.
- `dpmaster/` — plane A service implementation (`dpmaster`), standalone, no dependency on
  the client or on SAPIE.

## Deliberate boundaries

1. The DP master protocol is implemented from its own specification, not by linking or copying
   `master-server/` sources (ADR-0002).
2. Demonware wire handling is never coupled to SAPIE protobuf (ADR-0004). No Demonware service is
   claimed to work; only what the client demonstrably contains is documented.
3. The client is not patched. Configuration is external (ADR-0003), so the original binary keeps
   working and the configuration remains auditable.
