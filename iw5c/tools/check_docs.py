#!/usr/bin/env python3
"""Consistency checks for the project documentation.

Fails on claims that are known to be stale, such as describing the client's master endpoint as
unknown, using an old SAPIE commit, or indexing a document that does not exist.

Stdlib only. Reads files; writes nothing; no network access.

Usage:
    python3 iw5c/tools/check_docs.py
    python3 iw5c/tools/check_docs.py --self-test
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENDPOINT = "204.216.214.159"
SAPIE_COMMIT = "d4013b4c"

SKIP_DIRS = {"build", ".git", "node_modules", "deps"}


def markdown_files() -> list[Path]:
    files = []
    for path in ROOT.rglob("*.md"):
        if any(part in SKIP_DIRS for part in path.parts):
            continue
        files.append(path)
    return sorted(files)


STALE_ENDPOINT = re.compile(
    r"master[-\s]*(?:server\s*)?endpoint[^\n]{0,80}?\bunknown\b", re.IGNORECASE
)
EXEMPT = ("superseded", "no longer unknown", "not unknown", "~~")


def stale_endpoint_hits(text: str) -> list[str]:
    hits = []
    for number, line in enumerate(text.splitlines(), 1):
        if not STALE_ENDPOINT.search(line):
            continue
        if any(marker in line.lower() for marker in EXEMPT):
            continue
        hits.append(f"line {number}: {line.strip()[:120]}")
    return hits


def check(verbose: bool) -> list[str]:
    problems: list[str] = []
    docs = markdown_files()

    # 1. No document may still claim the master endpoint is unknown.
    for path in docs:
        for hit in stale_endpoint_hits(path.read_text(encoding="utf-8", errors="replace")):
            problems.append(f"{path.relative_to(ROOT)}: stale endpoint claim at {hit}")

    # 2. Every document that states the endpoint must state the resolved value.
    required = [
        "iw5c/docs/reverse-engineering/NETWORK_MAP.md",
        "iw5c/docs/reverse-engineering/EVIDENCE.md",
        "iw5c/docs/reverse-engineering/PROTOCOLS.md",
        "iw5c/docs/reverse-engineering/ARCHITECTURE.md",
        "iw5c/docs/reverse-engineering/FUNCTION_MAP.md",
        "iw5c/README.md",
        "iw5c/config/iw5-client.ini",
        "PROJECT_STATUS.md",
        "handoff.md",
    ]
    for name in required:
        path = ROOT / name
        if not path.exists():
            problems.append(f"{name}: required document is missing")
            continue
        if ENDPOINT not in path.read_text(encoding="utf-8", errors="replace"):
            problems.append(f"{name}: does not mention the resolved endpoint {ENDPOINT}")

    # 3. The evidence ledger must not classify the endpoint itself as UNKNOWN.
    ledger = ROOT / "iw5c/docs/reverse-engineering/EVIDENCE.md"
    if ledger.exists():
        for number, line in enumerate(ledger.read_text(encoding="utf-8").splitlines(), 1):
            lowered = line.lower()
            if "master endpoint" in lowered and lowered.rstrip().endswith("| unknown |"):
                problems.append(f"{ledger.relative_to(ROOT)}:{number}: endpoint row still UNKNOWN")

    # 4. SAPIE commit references must use the verified HEAD.
    for path in docs:
        text = path.read_text(encoding="utf-8", errors="replace")
        if "1c00d33" in text:
            problems.append(f"{path.relative_to(ROOT)}: stale SAPIE commit 1c00d33")
    adr = ROOT / "iw5c/docs/decisions/ADR-0004-sapie-integration.md"
    if adr.exists() and SAPIE_COMMIT not in adr.read_text(encoding="utf-8"):
        problems.append("ADR-0004: does not reference the verified SAPIE commit " + SAPIE_COMMIT)

    # 5. The dwstub example port must stay labelled as an example, not asserted.
    for name in ("dwstub/config/dwstub.ini", "dwstub/README.md"):
        path = ROOT / name
        if not path.exists():
            problems.append(f"{name}: missing")
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if "3074" in text and "UNKNOWN" not in text and "example" not in text.lower():
            problems.append(f"{name}: 3074 used without an example/UNKNOWN caveat")

    # 6. The docs index must only reference files that exist.
    index = ROOT / "iw5c/docs/README.md"
    if not index.exists():
        problems.append("iw5c/docs/README.md: missing")
    else:
        base = index.parent
        for token in set(re.findall(r"[A-Za-z0-9_./-]+\.md", index.read_text(encoding="utf-8"))):
            if token.startswith(("http://", "https://")):
                continue
            if not (base / token).resolve().exists():
                problems.append(f"iw5c/docs/README.md: broken reference '{token}'")

    # 7. handoff.md must carry the authoritative block and the correction marker.
    handoff = ROOT / "handoff.md"
    if handoff.exists():
        text = handoff.read_text(encoding="utf-8", errors="replace")
        if "CURRENT STATE" not in text:
            problems.append("handoff.md: missing CURRENT STATE section")
        if ENDPOINT not in text:
            problems.append("handoff.md: does not record the resolved endpoint")
        if "The master endpoint is built from obfuscated stack immediates" in text \
                and "SUPERSEDED 2026-12-04" not in text:
            problems.append("handoff.md: old endpoint paragraph is not marked superseded")

    # 8. The capture runbook must state that the port is observed, not assumed.
    runbook = ROOT / "dwstub/docs/CAPTURE_RUNBOOK.md"
    if not runbook.exists():
        problems.append("dwstub/docs/CAPTURE_RUNBOOK.md: missing")
    else:
        text = runbook.read_text(encoding="utf-8")
        if "must be observed" not in text:
            problems.append("CAPTURE_RUNBOOK.md: does not require observing the auth port")

    # 9. ADRs referenced as a set must all exist.
    for number in range(1, 5):
        matches = list((ROOT / "iw5c/docs/decisions").glob(f"ADR-000{number}-*.md"))
        if not matches:
            problems.append(f"iw5c/docs/decisions: ADR-000{number} is missing")

    if verbose and not problems:
        print(f"checked {len(docs)} markdown files; no stale claims found")
    return problems


SELF_TEST_CASES = [
    ("The master endpoint remains UNKNOWN.", True),
    ("The master endpoint is `204.216.214.159:20810`.", False),
    ("SUPERSEDED 2026-12-04: the master endpoint was UNKNOWN.", False),
    ("The Demonware port is UNKNOWN.", False),
]


def self_test() -> int:
    failures = 0
    for text, expected in SELF_TEST_CASES:
        detected = bool(stale_endpoint_hits(text))
        if detected != expected:
            failures += 1
            print(f"self-test: '{text}' detected={detected}, expected={expected}")
    print(f"self-test: {len(SELF_TEST_CASES) - failures}/{len(SELF_TEST_CASES)} cases correct")
    return 1 if failures else 0


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self-test", action="store_true", help="verify the stale-claim detector")
    parser.add_argument("--verbose", action="store_true")
    args = parser.parse_args()

    if args.self_test:
        return self_test()

    problems = check(args.verbose)
    for problem in problems:
        print(f"FAIL {problem}")
    if problems:
        print(f"\n{len(problems)} documentation problem(s)")
        return 1
    print("documentation check: ok")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
