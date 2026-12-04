# Protocols

Four protocols are in scope. Each section states its evidence class.

## 1. DP Master Server protocol (id Tech) — CONFIRMED

Evidence: `master-server/src/**` (read-only reference) and the loopback implementation in
`dpmaster/`, verified by tests.

### Framing

```
+----------------+---------------------+---------+
| 0xFF 0xFF 0xFF 0xFF | <command>       | [ <data> ] |
+----------------+---------------------+---------+
```

- A datagram is a command if it is longer than 4 bytes and starts with `FF FF FF FF`.
- Command and data are separated by the first `' '`, `'\n'` or `'\0'` after byte 4.
- Server replies use the same framing.

### Commands (client/server → master)

| Command | Data | Purpose |
| --- | --- | --- |
| `getservers` | `<game> <protocol>` | Request the registered server list. `game` is one of `IW4 IW5 IW6 IW7 S1 T7` (case sensitive). |
| `heartbeat` | — | Register/refresh the sender's address. New entries are queued for a ping. |
| `infoResponse` | info string | Reply to `getinfo`; registers the server for listings. |
| `getbots` | — | Request the bot-name list. |
| `patchKillList`, `getinfo` | — | Sent by the master (or older tooling); the kill list is an AlterWare extension not required by the client. |

### Commands (master → game server)

| Command | Data | Expected reply |
| --- | --- | --- |
| `getinfo` | challenge string | `infoResponse` whose `challenge` field equals it |

### `infoResponse` info string

Quake-style `\key\value` pairs. Fields consumed by the master:

| Key | Meaning |
| --- | --- |
| `gamename` | `IW4`/`IW5`/... — unknown values drop the entry |
| `challenge` | must equal the challenge that was sent |
| `protocol` | integer, matched against `getservers` |
| `hostname` | displayed name, also filtered against bad-name substrings |
| `clients` | total players |
| `bots` | bots included in `clients` (real players = clients − bots, clamped 0..18) |

### `getserversResponse` payload

```
'\' + IPv4(4, network order) + port(2, network order)   (repeated)
'\' 'E' 'O' 'T' 0x00 0x00 0x00
```

- Entries are 7 bytes on the wire.
- Packets are flushed at ≥ 1400 bytes of payload; only the final packet carries `EOT`.
- An empty listing is a single payload of `\EOT\0\0\0`.
- The client stops reading on `EOT`; a missing `EOT` is an incomplete listing.

### Endpoint compiled into `iw5-mod.exe`

`0xa71b66d` resolves `204.216.214.159:20810` (XOR-obfuscated constant, formatted with
`va("%s:%hu", host, 0x514a)`), i.e. the stock client talks DP to that address on the DP default
port. The value is derived statically; it was **not** contacted during this work. Because the port
is a literal in that function, `net_masterServerPort` does not retarget discovery
(STRONGLY INFERRED: the dvar name exists in the name table, the builder does not read it).

### Lifecycle

1. Game server sends `heartbeat` → entry created in state `needs_ping`.
2. Master sends `getinfo <challenge>`; entry becomes `pinged`.
3. Valid `infoResponse` → `registered`, included in `getservers` for its game/protocol.
4. Master re-pings only after the next `heartbeat` (state returns to `needs_ping`).
5. Entry removed when unanswered for `pending_timeout` (120 s) or stale for
   `registered_timeout` (900 s), on a T7 protocol below the floor, on a blocked name, or above the
   configured per-IP / per-game caps.

## 2. Demonware service protocol — STRONGLY INFERRED

Evidence: `open-iw5/src/game/demonware/**` (a reference client implementation) plus the RTTI and
hostnames inside `iw5-mod.exe`. No controlled capture exists, so exact field values used by
iw5-mod are UNKNOWN.

TCP message framing as implemented by the reference:

```
int32 size            (payload size, little endian)
bool  encrypted
int32 seed            (only when encrypted; IV = tiger(seed bytes))
payload:
  encrypted: int32 checksum (0xDEADBEEF) | uint8 type | service payload
  plain:     uint8 type | service payload
```

- Encryption is 3DES with a 24-byte key and a Tiger-derived IV.
- `size == 200` is a connection-id message answered with type 4 and id `0xFD`.
- Service replies use type 1 with a transaction id, error code, object count and serialised objects.
- Service replies are DES3-encrypted by default.
- `service_server` maps a service name to its id with Jenkins one-at-a-time hashing.
- STUN is UDP with separate addressing (see `open-iw5/src/game/demonware/stun_server.cpp`).

Status for this project: documented, **not implemented as a service**. A capture-only observer
(`dwstub/`) records what the client actually sends, tests the reference framing without
asserting it, and can replay operator-supplied replies. No Demonware handshake is claimed or
invented; the framing above is UNKNOWN for `iw5-mod.exe` until a controlled capture exists.

## 3. Steam API — CONFIRMED (API boundary), UNKNOWN (network)

`iw5-mod.exe` loads `steam_api.dll` dynamically and calls the flat `SteamAPI_*` exports listed in
`NETWORK_MAP.md`. Steam itself runs in-process; whatever transport a replacement implements is
private to that replacement. SAPIE replaces this surface and speaks its own protocol.

## 4. SAPIE game protocol — CONFIRMED (from SAPIE sources)

- TCP, default port 47584, optional TLS.
- Framing: 4-byte **big-endian** length + one `sapie.Frame` protobuf, max 1 MiB.
- First frame must be `LoginRequest`; success returns `LoginResponse` with a server-assigned
  SteamID, persona name and session token; friends are included.
- Covers friends, presence, lobbies, invites, achievements/stats, remote storage, P2P signalling
  and relay (`proto/sapie.proto`, `docs/PROTOCOL.md`).

This protocol has no relationship to Demonware and is not bridged to it.
