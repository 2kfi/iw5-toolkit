# bdAuth capture runbook

How to capture `iw5-mod.exe`'s Demonware auth traffic with `dwstub` and how to read the result.
Everything here stays on a machine you control. No production service is contacted, and no reply is
invented.

## What is already known, and what this capture is for

| Known | Unknown |
| --- | --- |
| The client has a Demonware stack (bdLSGHello, bdSteamAuth, bdDediAuth, …) | which TCP port bdAuth uses |
| Auth/lobby hostnames are compiled in (`mw3-*-auth/lobby.prod.demonware.net`) | the real framing on the wire |
| The DP master endpoint is `204.216.214.159:20810` | the auth token flow after the first message |
| The open-iw5 reference framing (LE32 size, encrypted flag, seed, checksum, type) | whether that framing applies to this build |

Goal of one capture: a byte-accurate transcript of the first client→server exchange, plus the port,
so the framing question can be answered from evidence instead of assumption.

## 0. Self-test before touching the game

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure     # 3/3 must pass
```

`test_server` already proves accept → capture → hexdump → frame summary works over a real socket.
If it fails, fix the tool before blaming the game.

## 1. Discover the auth port (do not guess it)

The port is not in the docs and must be observed. On the isolated test machine:

1. Start a local packet capture filtered to the resolved auth host, e.g.
   `tshark -i <iface> -f "host <auth-ip> and tcp" -w auth.pcapng`.
2. Launch the game and reach the point where it tries to sign in.
3. Read the destination port from the SYN, e.g. `tshark -r auth.pcapng -T fields -e tcp.dstport | sort -u`.

That port is what `dwstub` must listen on. If the client never resolves or never connects, stop and
record that — it is a finding, not a reason to invent a port.

## 2. First pass — observe only

Point the client's auth hostname at the stub. Either add a hosts entry by hand or use the block
`iw5c render --hosts` already produces for the compiled-in names.

```bash
# on the stub host
./build/dwstub --config config/dwstub.ini --port <observed-port>
# reply_on must stay "never" for the first pass; output_dir points at an empty directory
```

Windows: `ipconfig /flushdns` after editing hosts, then confirm with `ping <service-name>` that the
name resolves to the stub host.

Start the game and let it reach the sign-in attempt. Do not send anything back.

## 3. Read `session.log`

Each chunk produces one block:

```
== #1 28 byte(s) at 0 ==
00000000  1c 00 00 00 00 01 ...                          |................|
[ascii]
...
[frame] size=28 encrypted=0 type=1 total=33
```

| Observation | Meaning | Next action |
| --- | --- | --- |
| no `connection #` line | client did not connect: wrong port, stale DNS cache, different hostname, or a non-TCP transport | re-check the pcap: was there any SYN, and to which host/port? |
| connection, zero bytes, then close | client waits for the server to speak first | record it; the handshake is server-first, so a canned server greeting is needed before more client data appears |
| `[decode] offset 0: length field N outside 1..…` | reference framing does not fit (wrong endianness or header layout) | record N and the first 16 bytes; compare N as BE and LE in the evidence file |
| `[decode] ... incomplete frame` | plausible length but the client stopped early | keep the partial buffer; a second capture with a longer wait may complete it |
| `[frame] ... encrypted=0 type=T` | candidate plain frame; `T` is meaningful | record `T` and payload bytes |
| `[frame] ... encrypted=1` | candidate encrypted frame; `type` is ciphertext, not a message id | record seed/checksum only as correlation values, never as semantics |
| connection closes right after N bytes | the client gave up waiting | note N and whether the close was FIN or RST (from the pcap) |

The tool never pads a partial frame. A `[decode]` note is the useful result: it falsifies the
reference framing without substituting a guess.

## 4. Second pass — optional replay

Only after pass 1 has produced bytes you can explain, you may replay server-side bytes you already
have (for example from a second controlled capture or a documented fixture):

```bash
printf '01 00 00 00 00 ...\n' > replies.hex
# stub.reply_hex_file = replies.hex, stub.reply_on = connect
```

Watch what the client sends next. Each replay step is recorded in `session.log` as
`sent N canned byte(s)`. Never label a session "authenticated" from this alone; the client may
close, retry, or send garbage in response.

## 5. Record the capture

Keep these together in one evidence directory:

- `session.log` and every `conn-N.bin`
- `auth.pcapng` (port, retransmits, FIN/RST)
- `iw5-mod.exe` sha256 (`f7d93430f59d281cf129b36b90044c63522cf6e2c0eeb2991b5d0dad42b61fda` for the
  build analysed here; record the actual one)
- the exact hosts-file lines and `config_mp.cfg` used
- OS build, date/time, and whether any proxy/VPN was active

Redact anything personal before sharing: account names, tokens, Steam IDs, machine identifiers.

## 6. Feed the result back into the project

| Result | Documentation change |
| --- | --- |
| Port observed | `NETWORK_MAP.md` Demonware "Ports" row becomes CONFIRMED with the value |
| Frames decode cleanly | `PROTOCOLS.md` and `FRAMING.md`: framing moves to CONFIRMED for this build |
| Frames do not decode | record the refuting bytes and update `FRAMING.md` "what would refute it" |
| Server speaks first | note it in `PROTOCOLS.md` connection lifecycle; add the greeting bytes to the runbook |

Until one of those happens, the framing stays labelled UNKNOWN for `iw5-mod.exe`.

## Limits of this procedure

- TCP/IPv4 only; the stub does not speak TLS and does not inspect UDP/STUN.
- A hosts redirect cannot change a baked-in IP endpoint; Demonware is resolved by name, the DP
  master is not (`204.216.214.159:20810`).
- No auth bypass, credential extraction, anti-cheat or DRM work is part of this capture.
