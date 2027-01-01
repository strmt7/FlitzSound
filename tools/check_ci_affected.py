"""Conservative exact Git metadata gate: isolated prose/guard changes only.

No Git/network or file bodies here. An unrecognized event, path, mode, wire,
or empty comparison must run the full ordinary CI matrix.
"""
import re
import sys

MAX_WIRE = 2_097_152
MAX_ROWS = 8192
PROSE = frozenset((
    "LICENSING.md",
    "docs/ARCHITECTURE.md",
    "docs/COMPETITORS.md",
    "docs/FUTURE_IMPLEMENTATION_PLAN.md",
    "docs/PLAN.md",
    "docs/PLAYER_OUTPUT.md",
    "docs/PRIVACY-POLICY-OUTLINE.md",
    "docs/ROADMAP.md",
    "docs/UNSIGNED-BINARIES.md",
))
GUARD = frozenset((
    ".github/workflows/flitz-workflow-limit-guard.yml",
    "tools/ci/flitz_workflow_size_guard.py",
    "tools/ci/test_flitz_workflow_size_guard.py",
))
ROW = re.compile(rb":([0-7]{6}) ([0-7]{6}) ([0-9a-f]{40}) ([0-9a-f]{40}) ([AMDTU])\Z")
PATH = re.compile(rb"[ -~]{1,1024}\Z")
ZERO = b"0" * 40


class Hold(ValueError):
    pass


def need(ok):
    if not ok:
        raise Hold("unproved changed-path wire")


def changes(raw):
    need(type(raw) is bytes and 0 < len(raw) <= MAX_WIRE and raw.endswith(b"\0"))
    n = raw.count(b"\0")
    need(n % 2 == 0 and 0 < n <= 2 * MAX_ROWS)
    entries = raw[:-1].split(b"\0")
    rows = []
    seen = set()
    for i in range(0, len(entries), 2):
        m = ROW.fullmatch(entries[i])
        path = entries[i+1]
        need(m is not None and PATH.fullmatch(path) and b"\\" not in path and
             all(x not in (b"", b".", b"..") for x in path.split(b"/")))
        name = path.decode("ascii")
        need(name.casefold() not in seen)
        seen.add(name.casefold())
        oldmode, newmode, oldoid, newoid, status = m.groups()
        # The complete diff was requested with --no-renames and --abbrev=40.
        # The full mode/type/oid tuple is preserved; only simple added/modified
        # ordinary regular blobs at a specifically reviewed role may be ignored.
        rows.append((name, oldmode, newmode, oldoid, newoid, status))
    return rows


def decision(raw):
    try:
        roster = changes(raw)
    except Hold:
        return "FULL"
    for name, oldmode, newmode, oldoid, newoid, status in roster:
        if name not in PROSE | GUARD or newmode != b"100644" or newoid == ZERO:
            return "FULL"
        if status == b"A":
            if name in GUARD or oldmode != b"000000" or oldoid != ZERO:
                return "FULL"
        elif status == b"M":
            if oldmode != b"100644" or oldoid == ZERO or oldoid == newoid:
                return "FULL"
        else:
            return "FULL"
    return "ISOLATED"


def main(args):
    # No path arguments; the complete bounded Git metadata is stdin from the
    # trusted exact event/checkout/ancestor gate. Output is one finite scalar.
    if args:
        return 78
    raw = sys.stdin.buffer.read(MAX_WIRE + 1)
    print(decision(raw))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
