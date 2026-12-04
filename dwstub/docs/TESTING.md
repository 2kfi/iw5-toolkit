# Testing — `dwstub`

| Area | Status |
| --- | --- |
| Hexdump, ASCII extraction, hex parsing | Implemented, built, unit tested |
| Candidate frame decode (plain, encrypted, concatenated, truncated, implausible) | Implemented, built, unit tested |
| Configuration validation | Implemented, built, unit tested |
| TCP accept, capture to disk, frame summary | Implemented, built, integration tested (real loopback socket) |
| Canned reply on connect | Implemented, built, integration tested |
| Canned reply on each data chunk | Implemented, not covered by an automated test |
| Against `iw5-mod.exe` | **Not verified** (no Windows runtime) |

## Commands

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Observed 2026-12-04: clean build with `-Wall -Wextra -Wpedantic`; 3/3 tests pass.

### `test_inspect`
Plain frame, encrypted frame with seed and checksum, two concatenated frames, truncated frame,
zero/oversized length, trailing bytes, hexdump offsets and ASCII, printable-string extraction.

### `test_config`
Defaults, unknown key, `port` range, `max_frame_bytes = 0`, invalid `reply_on`, `reply_on` without a
reply file, key without `=`, hex parsing with separators and invalid input, `describe()`.

### `test_server`
Starts the stub on an ephemeral port, connects a real TCP socket, sends one plain frame and checks:
one session, exact byte count, one candidate frame, and that `conn-1.bin` and `session.log` contain
the received bytes. A second instance replays `de ad be ef` on connect and the test asserts the
client receives exactly those four bytes.

## Not tested

- No capture from the actual game, so the framing hypothesis is unvalidated against `iw5-mod.exe`.
- Timeout/`SO_RCVTIMEO` paths only exercised indirectly by the reply test.
