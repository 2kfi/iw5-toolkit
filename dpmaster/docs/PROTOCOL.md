# dpmaster wire protocol

Authoritative description with evidence:
`../../iw5c/docs/reverse-engineering/PROTOCOLS.md`. This is the implementation summary.

## Request

`FF FF FF FF` + command + optional (`20` + data)

## Responses

| Request | Response |
| --- | --- |
| `getservers <game> <protocol>` | one or more `getserversResponse <payload>` |
| `getbots` | `getbotsResponse` with newline-separated names |
| `heartbeat` | none |
| `infoResponse` | none |

## Server-list payload

7 bytes per server: `\` `IP[4 big-endian]` `port[2 big-endian]`, then `\EOT\0\0\0`.
Flush at 1400 payload bytes; only the last datagram carries EOT.

## Registration lifecycle

`heartbeat` -> `needs_ping` -> master sends `getinfo <challenge>` -> `pinged` -> valid
`infoResponse` -> `registered`. Expiry and quota rules are in the server README.

## infoResponse fields used

`gamename`, `challenge`, `protocol`, `hostname`, `clients`, `bots`.
