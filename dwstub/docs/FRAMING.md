# Framing hypotheses used by the inspector

The inspector does not define the client's protocol. It tests one documented hypothesis and reports
where the hypothesis stops fitting.

## Source of the hypothesis

`open-iw5/src/game/demonware/**` (a separate open-source reference client) describes:

```
int32 size        little-endian, size of the payload that follows
uint8 encrypted
int32 seed        present only when encrypted
payload:
  encrypted: int32 checksum (0xDEADBEEF) | uint8 type | service payload
  plain:     uint8 type | service payload
```

Evidence class: **STRONGLY INFERRED** for the reference implementation, **UNKNOWN** for
`iw5-mod.exe`. The binary confirms that a Demonware client stack exists (RTTI and hostnames) but not
this layout.

## How `dwstub` applies it

| Condition | Result |
| --- | --- |
| fewer than 4 bytes buffered | nothing decoded, no note |
| declared size `0` or `> max_frame_bytes` | `[decode] ... outside 1..N`, remainder unparsed |
| declared size plausible but frame incomplete | `[decode] ... incomplete frame`, no frame emitted |
| encrypted flag set, declared size `< 5` | `[decode] ... too short for checksum+type` |
| complete frame | `[frame] size=… encrypted=… type=… total=… [seed=… checksum=…]` |
| trailing bytes `< 4` | `[decode] ... trailing byte(s)` |

A frame is only emitted when the declared length fits inside the bytes actually received. The tool
never pads, guesses or fabricates a payload.

## What would confirm or refute it

- Every client chunk producing clean `[frame]` boundaries with plausible `type` values supports the
  hypothesis.
- A `[decode]` note means the hypothesis is wrong for this client (endianness, header layout, or
  transport framing). That note is the useful output: it narrows the search space without inventing
  a replacement.
- Because the encrypted payload is not decrypted, `type` is only meaningful for unencrypted frames.
  For encrypted frames the byte is ciphertext; it is reported for correlation, not interpreted.

## What remains unknown

- Endianness on the wire for `iw5-mod.exe` (the reference is little-endian).
- Whether the seed precedes or follows the payload, and its exact IV derivation.
- Whether a separate UDP/STUN path carries part of the handshake.
- Authentication tokens, session identifiers and the auth service name-to-id mapping.

None of these are asserted by the tool or by the project documentation.
