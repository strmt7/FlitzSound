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
import stat
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Globals/functions whose rebinding silently changes gate
# semantics while CONSTANTS and substring checks stay clean
# (wave203: e.g. a second `GIB = 1` makes every `2 * GIB`
# floor trivial; a second integer_verdict replaces the gate).
_CRITICAL_GLOBALS = {
    "CONSTANTS", "GIB", "COMPILE_FLOOR_BYTES",
    "PROBE_FLOOR_BYTES", "ANALYZER_FLOOR_BYTES",
    "COMPILE_FLAGS",
    "EXPECTED_ACCOUNTING_ARM", "_STAGE_TOPK", "_STAGE_TRACKS",
    "STAGES", "CONSTANT_KEYS", "ENV_ORDER", "META_FIELDS",
    "_PRECALIB_META_FIELDS", "PRECALIB_TRACKS",
    "EXPECTED_HELDOUT_FLAC", "EXPECTED_HELDOUT_WAV", "CALIB_N",
    "HEADER_LINE_CAP", "EXTENT_CAP", "VALUE_LO", "VALUE_HI",
    "_AGG_CMP",
}
_KEY_FUNCTIONS = {
    "integer_verdict", "stage_verdict", "check_floor",
    "gate_floor_bytes", "check_constants_complete",
    "validity_checklist", "cross_stage_consistency",
    "_agg_from_rows", "_rows_agg_reasons",
    "_valid_precalib_record", "_valid_precalib_exists",
    "_prior_factory", "parent", "precalib_parent",
    "derive_attempt", "strict_loads", "parse_splits",
    "enumerate_dumpdir", "check_probe_stdout",
    "check_per_leaf_text", "check_analyzer_text", "check_meta",
    "measure_child", "env_compile", "env_probe", "env_analyzer",
    "compile_argv", "probe_argv", "analyzer_argv",
    "_pin_normalized", "dry_run", "main",
}
_MUTATORS = {"update", "setdefault", "pop", "popitem", "clear",
             "append", "extend", "insert", "remove", "sort",
             "reverse", "__setitem__", "__delitem__", "__ior__"}


_TEXT_CAP = 2 * 1024 * 1024
_CONST_DEPTH = 32
_CONST_NODES = 512
_CONST_ITEMS = 128
_CONST_STRING = 4096
_CONST_BITS = 64


def _read_regular_text(path):
    # The checklist consumes small tracked source/metadata text only. Bound
    # every read to the original regular extent, and refuse a changed name.
    def mark(st):
        return (st.st_dev, st.st_ino, st.st_mode, st.st_nlink, st.st_uid,
                st.st_gid, st.st_size, st.st_mtime_ns, st.st_ctime_ns)

    named = os.lstat(path)
    if not stat.S_ISREG(named.st_mode) or not 0 <= named.st_size <= _TEXT_CAP:
        raise ValueError(f"not bounded regular text: {path}")
    before = mark(named)
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW
                 | getattr(os, "O_NONBLOCK", 0))
    try:
        if mark(os.fstat(fd)) != before or mark(os.lstat(path)) != before:
            raise ValueError(f"text identity changed: {path}")
        remaining = named.st_size
        chunks = []
        while remaining:
            if len(chunks) >= 32:
                raise ValueError(f"text read count exceeded: {path}")
            chunk = os.read(fd, min(remaining, 1 << 20))
            if not chunk or len(chunk) > remaining:
                raise ValueError(f"text extent changed: {path}")
            chunks.append(chunk)
            remaining -= len(chunk)
        if os.read(fd, 1) or mark(os.fstat(fd)) != before \
                or mark(os.lstat(path)) != before:
            raise ValueError(f"text identity changed: {path}")
    finally:
        os.close(fd)
    if mark(os.lstat(path)) != before:
        raise ValueError(f"text name changed after close: {path}")
    return b"".join(chunks).decode("utf-8")


def _bounded_constant(node, *, arithmetic):
    """Evaluate only the small literal/typed integer grammar used here.

    No arbitrary expression execution, string multiplication, unbounded
    shifts/intermediates, duplicate dictionary keys or recursive expansion.
    Preserve container types so an equal-looking list cannot prove a tuple.
    """
    budget = _CONST_NODES

    def checked_int(v):
        if type(v) is not int or v.bit_length() > _CONST_BITS:
            raise ValueError("critical integer exceeds bounded grammar")
        return v

    def visit(n, depth):
        nonlocal budget
        budget -= 1
        if budget < 0 or depth > _CONST_DEPTH:
            raise ValueError("critical constant exceeds AST budget")
        if isinstance(n, ast.Constant):
            v = n.value
            if type(v) is int:
                return checked_int(v)
            if type(v) is str and len(v) <= _CONST_STRING:
                return v
            if v is None or type(v) is bool:
                return v
        elif isinstance(n, ast.UnaryOp):
            if isinstance(n.op, (ast.USub, ast.UAdd)) or (
                    arithmetic and isinstance(n.op, ast.Invert)):
                v = checked_int(visit(n.operand, depth + 1))
                return checked_int(-v if isinstance(n.op, ast.USub) else
                                   +v if isinstance(n.op, ast.UAdd) else ~v)
        elif arithmetic and isinstance(n, ast.BinOp):
            a = checked_int(visit(n.left, depth + 1))
            b = checked_int(visit(n.right, depth + 1))
            if isinstance(n.op, ast.Add):
                return checked_int(a + b)
            if isinstance(n.op, ast.Sub):
                return checked_int(a - b)
            if isinstance(n.op, ast.Mult):
                return checked_int(a * b)
            if isinstance(n.op, (ast.LShift, ast.RShift)):
                if not 0 <= b < _CONST_BITS:
                    raise ValueError("critical shift exceeds bounded grammar")
                return checked_int(a << b if isinstance(n.op, ast.LShift)
                                   else a >> b)
            if isinstance(n.op, ast.BitOr):
                return checked_int(a | b)
            if isinstance(n.op, ast.BitAnd):
                return checked_int(a & b)
        elif isinstance(n, (ast.Tuple, ast.List)):
            if len(n.elts) > _CONST_ITEMS:
                raise ValueError("critical sequence exceeds item budget")
            values = [visit(e, depth + 1) for e in n.elts]
            return tuple(values) if isinstance(n, ast.Tuple) else values
        elif isinstance(n, ast.Dict):
            if len(n.keys) != len(n.values) or len(n.keys) > _CONST_ITEMS:
                raise ValueError("critical dictionary exceeds item budget")
            values = {}
            for key, value in zip(n.keys, n.values):
                k = visit(key, depth + 1)
                if type(k) not in (str, int) or k in values:
                    raise ValueError("invalid or duplicate critical dictionary key")
                values[k] = visit(value, depth + 1)
            return values
        raise ValueError("non-constant critical global value")

    return visit(node, 0)


def _same_constant(a, b):
    if type(a) is not type(b):
        return False
    if isinstance(a, (tuple, list)):
        return len(a) == len(b) and all(_same_constant(x, y)
                                       for x, y in zip(a, b))
    if isinstance(a, dict):
        return a.keys() == b.keys() and all(_same_constant(a[k], b[k])
                                            for k in a)
    return a == b


def amendment_section():
    doc = _read_regular_text(os.path.join(
        ROOT, "docs", "INHERIT_FORM2_PROTOCOL.md"))
    start = doc.index("## Wave-191 re-registration")
    return doc[start:]


def _root_name(node):
    while isinstance(node, (ast.Attribute, ast.Subscript)):
        node = node.value
    return node.id if isinstance(node, ast.Name) else None


def _is_alias_expr(node):
    """Expression evaluating to CONSTANTS or a mutable nested
    value of it (incl. shallow copies, which share nested
    mutables). CONSTANTS.get(...) copies an immutable scalar
    and is not an alias."""
    if isinstance(node, ast.Name):
        return node.id == "CONSTANTS"
    if isinstance(node, (ast.Attribute, ast.Subscript)):
        return _root_name(node) == "CONSTANTS"
    if isinstance(node, (ast.Tuple, ast.List, ast.Set)):
        return any(_is_alias_expr(e) for e in node.elts)
    if isinstance(node, ast.Dict):
        return any(_is_alias_expr(v) for v in node.values)
    if isinstance(node, ast.IfExp):
        return _is_alias_expr(node.body) or \
            _is_alias_expr(node.orelse)
    if isinstance(node, ast.BoolOp):
        return any(_is_alias_expr(v) for v in node.values)
    if isinstance(node, ast.Starred):
        return _is_alias_expr(node.value)
    if isinstance(node, ast.Call):
        # dict/list/set/tuple(CONSTANTS...) and CONSTANTS.copy()
        # are shallow: nested calib3 list stays shared.
        if isinstance(node.func, ast.Name) and node.func.id in (
                "dict", "list", "set", "tuple"):
            return any(_is_alias_expr(a) for a in node.args)
        if isinstance(node.func, ast.Attribute) and \
                node.func.attr == "copy":
            return _root_name(node.func) == "CONSTANTS"
    return False


def wrapper_constants():
    path = os.path.join(ROOT, "tools", "inherit_form2_wrapper.py")
    text = _read_regular_text(path)
    tree = ast.parse(text)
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
                and node.name in _CRITICAL_GLOBALS:
            raise ValueError(f"{node.name} shadowed by def/class")
        if isinstance(node, ast.alias) and \
                (node.asname in _CRITICAL_GLOBALS
                 or node.name in _CRITICAL_GLOBALS):
            raise ValueError("critical global shadowed by import")
        # Nested mutation: CONSTANTS["calib3"].append(...) /
        # CONSTANTS["calib3"][0] = ... (root of the chain).
        if isinstance(node, (ast.Attribute, ast.Subscript)) and \
                _root_name(node) in _CRITICAL_GLOBALS and \
                isinstance(node.ctx, (ast.Store, ast.Del)):
            raise ValueError("critical global mutated via "
                             "subscript/attr chain")
        if isinstance(node, ast.Call):
            func = node.func
            if isinstance(func, ast.Name) and func.id in (
                    "exec", "eval", "globals", "vars", "setattr",
                    "delattr"):
                raise ValueError(f"{func.id}() in wrapper "
                                 "(rebinding surface)")
            if isinstance(func, ast.Attribute) and \
                    func.attr in _MUTATORS and \
                    _root_name(func) in _CRITICAL_GLOBALS:
                raise ValueError("critical global mutated via "
                                 "mutator call")
            # Unbound dict.update(CONSTANTS, ...) mutates arg 0.
            if isinstance(func, ast.Attribute) and \
                    func.attr in _MUTATORS and \
                    isinstance(func.value, ast.Name) and \
                    func.value.id == "dict" and node.args and \
                    _root_name(node.args[0]) in _CRITICAL_GLOBALS:
                raise ValueError("critical global mutated via "
                                 "dict mutator")
        # Alias creation: C = CONSTANTS (or a mutable nested
        # value) lets later C[...] mutation bypass the name
        # scan above. Passing CONSTANTS as an argument/dict
        # value in pinned code is not an assignment alias.
        alias_value = None
        if isinstance(node, ast.Assign):
            alias_value = node.value
        elif isinstance(node, (ast.AnnAssign, ast.NamedExpr)):
            alias_value = node.value
        elif isinstance(node, (ast.For, ast.AsyncFor,
                               ast.comprehension)) and isinstance(
                                   node.iter, (ast.Tuple, ast.List,
                                               ast.Set)):
            # for C in [CONSTANTS]: alias; iterating keys is not.
            alias_value = node.iter
        if alias_value is not None and _is_alias_expr(alias_value):
            raise ValueError("CONSTANTS aliased by assignment")
    # Critical globals: exactly the stores in module scope
    # (not function/class bodies), no global-store rebinding
    # from inside a function, key functions defined once.
    module_stores = {}

    def scan_module(node):
        for child in ast.iter_child_nodes(node):
            if isinstance(child, (ast.FunctionDef,
                                  ast.AsyncFunctionDef,
                                  ast.ClassDef, ast.Lambda)):
                continue
            if isinstance(child, ast.Name) and isinstance(
                    child.ctx, (ast.Store, ast.Del)):
                module_stores[child.id] = \
                    module_stores.get(child.id, 0) + 1
            scan_module(child)

    scan_module(tree)
    for name in _CRITICAL_GLOBALS:
        if module_stores.get(name, 0) != 1:
            raise ValueError(f"{name} stored "
                             f"{module_stores.get(name, 0)} times at "
                             "module level (missing/rebinding?)")
    defs = {}
    for node in tree.body:
        if isinstance(node, (ast.FunctionDef,
                             ast.AsyncFunctionDef)):
            defs[node.name] = defs.get(node.name, 0) + 1
    for name in _KEY_FUNCTIONS:
        if defs.get(name, 0) != 1:
            raise ValueError(f"{name} defined "
                             f"{defs.get(name, 0)} times "
                             "(missing/redefinition?)")
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef,
                             ast.AsyncFunctionDef)):
            declared = {n for sub in ast.walk(node)
                        if isinstance(sub, ast.Global)
                        for n in sub.names}
            rebound = declared & _CRITICAL_GLOBALS
            if rebound and any(
                    isinstance(sub, ast.Name)
                    and sub.id in rebound
                    and isinstance(sub.ctx,
                                   (ast.Store, ast.Del))
                    for sub in ast.walk(node)):
                raise ValueError("critical global rebound via "
                                 "global store in function")
    # Value checks: existence/substring presence alone lets
    # GIB=1 (trivial floor), COMPILE_FLAGS="-O0", a bogus
    # pinned_commit, or tampered labels pass while every
    # substring check stays green. Pin the scalar critical
    # globals and the filled CONSTANTS values this checker
    # claims to re-derive.
    assigned = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and len(node.targets) == 1:
            tgt, val = node.targets[0], node.value
            if isinstance(tgt, ast.Name):
                assigned[tgt.id] = val
            elif isinstance(tgt, ast.Tuple) and isinstance(
                    val, ast.Tuple) and \
                    len(tgt.elts) == len(val.elts):
                for e, v in zip(tgt.elts, val.elts):
                    if isinstance(e, ast.Name):
                        assigned[e.id] = v
    expected_globals = {
        "GIB": 1 << 30,
        "COMPILE_FLAGS": "-O3 -fopenmp -std=c++20 -I core/include",
        "EXPECTED_ACCOUNTING_ARM": "fix+re-register",
        "EXPECTED_HELDOUT_FLAC": 105,
        "EXPECTED_HELDOUT_WAV": 6,
        "CALIB_N": 3,
        "PRECALIB_TRACKS": 3,
        "HEADER_LINE_CAP": 1 << 20,
        "EXTENT_CAP": 1 << 22,
        "VALUE_LO": -(1 << 62),
        "VALUE_HI": (1 << 62) - 1,
        "STAGES": ("calib3", "gate-topk3", "gate-topk8"),
        "_STAGE_TOPK": {"calib3": 3, "gate-topk3": 3,
                        "gate-topk8": 8},
        "_STAGE_TRACKS": {"calib3": 3, "gate-topk3": 105,
                          "gate-topk8": 105},
    }
    for name, want in expected_globals.items():
        if name not in assigned:
            raise ValueError(f"{name} has no constant assignment")
        got = _bounded_constant(assigned[name], arithmetic=True)
        if not _same_constant(got, want):
            raise ValueError(f"{name}={got!r}, expected {want!r}")
    consts = _bounded_constant(found[0].value, arithmetic=False)
    if type(consts) is not dict:
        raise ValueError("CONSTANTS must be a dictionary")
    pin = consts.get("pinned_commit")
    if pin is not None and not (
            isinstance(pin, str)
            and re.fullmatch(r"[0-9a-f]{40}", pin)):
        raise ValueError(f"pinned_commit not 40 lowercase hex: "
                         f"{pin!r}")
    if consts.get("splits_label") != \
            "wave5-ai-data/splits387.json":
        raise ValueError("splits_label mismatch: "
                         f"{consts.get('splits_label')!r}")
    if consts.get("dumpdir_label") != \
            "wave191-registration/staged-dumps":
        raise ValueError("dumpdir_label mismatch: "
                         f"{consts.get('dumpdir_label')!r}")
    return consts, text


def _main_inner():
    sec = amendment_section()
    consts, wrapper = wrapper_constants()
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
    check("F4 floors compile 1.25 GiB / probe 256 MiB in wrapper",
          "COMPILE_FLOOR_BYTES = 5 * GIB // 4" in wrapper
          and "PROBE_FLOOR_BYTES = GIB // 4" in wrapper
          and "ANALYZER_FLOOR_BYTES = GIB // 4" in wrapper
          and "Wave-389 new freeze F4" in sec
          and "compile >= 1.25 GiB" in sec
          and "precalib probe >= 256 MiB" in sec
          and "calib3 probe >= 256 MiB" in sec
          and "validator >= 1 GiB, unchanged" in sec)
    check("gate floor max(256MiB,4x calib RSS) in wrapper",
          "return max(GIB // 4, 4 * calib_peak_rss_kib * 1024)"
          in wrapper)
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
        blockers.append("pinned_commit unfilled: freeze commit "
                        "F + pin-fill changing only the pin line "
                        "owed (wrapper aborts exit 4 until then)")
    blockers.append("MemAvailable >= F4 floors at compile "
                    "(1.25 GiB) / precalib/calib probe (256 MiB) "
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


def main():
    if len(sys.argv) != 1:
        print(__doc__, file=sys.stderr)
        return 2
    try:
        return _main_inner()
    except (ValueError, KeyError, TypeError, AttributeError,
            SyntaxError, OSError) as e:
        # Malformed constants/amendment/files are a mismatch
        # (exit 3), never a traceback (exit 1).
        print(f"FAIL  checklist check: {e!r}")
        return 3


if __name__ == "__main__":
    sys.exit(main())
