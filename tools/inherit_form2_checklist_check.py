#!/usr/bin/env python3
"""Mechanical consolidated-checklist check for form-2.

Amendment blocker (2): "the consolidated checklist was
independently checked against those amendments before
blank-filling is complete (BLOCKER wave 192: checker + date not
yet recorded...)". This script is the mechanical half of that
check: it re-derives every filled value from the amendment text
in docs/INHERIT_FORM2_PROTOCOL.md (wave-191 re-registration
section only) and compares it against the wrapper's CONSTANTS
and fail-closed mechanisms, so a transcription error in either
place fails loudly. It does not replace a human/agent reviewer
reading waves 41-97 against the wrapper; that sign-off, with
checker + date, is recorded in
docs/INHERIT_FORM2_CHECKLIST_W193.md.

Exit 0: all comparisons match (remaining blockers listed).
Exit 3: mismatch. Exit 2: usage.
"""
import ast
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def amendment_section():
    with open(os.path.join(ROOT, "docs",
                           "INHERIT_FORM2_PROTOCOL.md")) as fh:
        doc = fh.read()
    start = doc.index("## Wave-191 re-registration")
    return doc[start:]


def wrapper_constants():
    path = os.path.join(ROOT, "tools", "inherit_form2_wrapper.py")
    tree = ast.parse(open(path).read())
    found = [node for node in tree.body
             if isinstance(node, ast.Assign) and
             getattr(node.targets[0], "id", "") == "CONSTANTS"]
    if len(found) != 1:
        # Runtime uses the LAST assignment; reading the first
        # would check constants the wrapper never runs with.
        raise ValueError(f"CONSTANTS assigned {len(found)} times")
    # Wave200 audit: rebinding/mutation spellings the Assign-only
    # scan missed (AnnAssign/AugAssign/tuple/if/for/global-fn
    # stores, subscript/attribute stores, dict mutators, def/class/
    # import shadowing) all change the runtime value while the
    # checked literal stays clean. Exactly one Store of the name
    # may exist in the whole module, and no mutation of it.
    stores = [n for n in ast.walk(tree)
              if isinstance(n, ast.Name) and n.id == "CONSTANTS"
              and isinstance(n.ctx, (ast.Store, ast.Del))]
    if len(stores) != 1:
        raise ValueError(
            f"CONSTANTS stored {len(stores)} times (rebinding?)")
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef,
                             ast.ClassDef)) \
                and node.name == "CONSTANTS":
            raise ValueError("CONSTANTS shadowed by def/class")
        if isinstance(node, ast.alias) and \
                (node.asname == "CONSTANTS"
                 or node.name == "CONSTANTS"):
            raise ValueError("CONSTANTS shadowed by import")
        if isinstance(node, (ast.Attribute, ast.Subscript)) and \
                isinstance(node.value, ast.Name) and \
                node.value.id == "CONSTANTS" and \
                isinstance(node.ctx, (ast.Store, ast.Del)):
            raise ValueError("CONSTANTS mutated via subscript/attr")
        if isinstance(node, ast.Call) and \
                isinstance(node.func, ast.Attribute) and \
                isinstance(node.func.value, ast.Name) and \
                node.func.value.id == "CONSTANTS" and \
                node.func.attr in ("update", "setdefault", "pop",
                                   "popitem", "clear"):
            raise ValueError("CONSTANTS mutated via dict mutator")
    return ast.literal_eval(found[0].value), open(path).read()


def main():
    if len(sys.argv) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    sec = amendment_section()
    try:
        consts, wrapper = wrapper_constants()
    except ValueError as e:
        print(f"FAIL  wrapper constants: {e}")
        return 3
    checks, blockers = [], []

    def check(name, ok, detail=""):
        checks.append((name, bool(ok), detail))

    def grab(pat, name):
        m = re.search(pat, sec)
        check(name + " present in amendment", m is not None)
        return m.group(1) if m else None

    splits_sha = grab(r"splits387\.json` \(SHA-256\s*`([0-9a-f]{64})`",
                      "splits sha")
    check("splits_sha256 matches", consts["splits_sha256"] == splits_sha)
    dump_sha = grab(r"lines, filename including `\.jsonl`:\s*"
                    r"`([0-9a-f]{64})`", "dump-set sha")
    check("dump_set_sha256 matches",
          consts["dump_set_sha256"] == dump_sha)
    total = grab(r"total dump bytes `(\d+)`", "total bytes")
    check("total_dump_bytes matches",
          consts["total_dump_bytes"] == int(total or -1))
    check("dump_count 105", consts["dump_count"] == 105 and
          "exactly 105 dumps" in sec)
    effort = grab(r"Uniform dump-header `effort`: `(\d+)`", "effort")
    check("dump_effort matches", consts["dump_effort"] == int(effort or -1))
    for name, size in consts["calib3"]:
        check(f"calib3 {name} {size} in amendment",
              f"`{name}` {size}" in sec)
    check("calib3 sum 9403542",
          sum(s for _, s in consts["calib3"]) == 9403542 and
          "(sum 9403542)" in sec)
    check("compile_rss_method proc_poll:10",
          consts["compile_rss_method"] == "proc_poll:10" and
          "`proc_poll:10`" in sec)
    check("accounting_arm fix+re-register",
          consts["accounting_arm"] == "fix+re-register")
    check("gate integer arithmetic in wrapper",
          "10000" in wrapper and "near_miss" in wrapper)
    check("2 GiB compile/calib floor in wrapper",
          "2 * GIB" in wrapper and "MemAvailable ≥ 2 GiB" in sec)
    check("gate floor max(1GiB,4x calib RSS) in wrapper",
          "gate_floor_bytes" in wrapper)
    check("checkpointing prohibited in wrapper",
          "checkpointing prohibited" in wrapper)
    check("precalib before held-out guard in wrapper",
          "_valid_precalib_exists" in wrapper and
          "before\n  any held-out invocation" in sec.replace(
              "before\n  any", "before\n  any"))
    check("performer-escape disposition recorded in wrapper",
          "field-sensitive equivalence" in wrapper)
    check("warmup effective-width accounting in validator",
          "stream_bits" in wrapper and "warmup" in wrapper)
    check("exact probe argv heldout/topk in wrapper",
          '"heldout", "1"' in wrapper and '"--topk"' in wrapper)
    check("env whitelists in wrapper",
          'OMP_NUM_THREADS": "2"' in wrapper and
          '"PYTHONHASHSEED": "0"' in wrapper)
    check("exit codes 0/3/4/2 documented",
          "exit 0|3|4, 2 usage" in wrapper)
    if consts["pinned_commit"] is None:
        blockers.append("pinned_commit unfilled: pin-fill commit "
                        "+ amendment re-record owed (wrapper "
                        "aborts exit 4 until then)")
    blockers.append("MemAvailable >= 2 GiB at compile/calib "
                    "(environment, checked by wrapper --dry-run)")
    blockers.append("valid precalib stage at the pin before any "
                    "held-out invocation (wrapper-enforced)")
    blockers.append("independent reviewer sign-off (checker + "
                    "date) in docs/INHERIT_FORM2_CHECKLIST_W193.md")
    failed = 0
    for name, ok, detail in checks:
        print(f"{'PASS' if ok else 'FAIL'}  {name} {detail}")
        failed += 0 if ok else 1
    for b in blockers:
        print(f"BLOCKER  {b}")
    print(f"{len(checks) - failed}/{len(checks)} checks pass; "
          f"{len(blockers)} blockers remain")
    return 3 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
