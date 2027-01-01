"""Qualify LLVM 18 frontend empty-profile baseline on invented C only."""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re
import resource
import shutil
import stat
import subprocess
import sys

CAP = 1 << 20
STOCK_CAP = 512 << 20
CLANG = "/usr/bin/clang-18"
PROFDATA = "/usr/bin/llvm-profdata-18"
COV = "/usr/bin/llvm-cov-18"
LD = "/usr/bin/ld"
EMPTY_SHOW = (b"Instrumentation level: Front-end\nFunctions shown: 0\n"
              b"Total functions: 0\nMaximum function count: 0\n"
              b"Maximum internal block count: 0\nBinary IDs: \n")
SOURCES = {
    "entry.c": b"extern int linked(int);\nint main(void) {\n    return linked(1) == 7 ? 0 : 1;\n}\n",
    "linked.c": b"int linked(int x) {\n    if (x == 1)\n        return 7;\n    return 3;\n}\n",
    "omitted.c": b"int omitted(int x) {\n    if (x == 0)\n        return 2;\n    return 9;\n}\n",
    "mismatch.c": b"int linked(int x) {\n    if (x > 0)\n        return 7;\n    if (x == 0)\n        return 3;\n    return -1;\n}\n",
}


# Finite typed diagnostic state only. It never reads an artifact or
# capture on a failure path and never discloses a path or raw child output.
PHASES = frozenset(("preflight", "capacity", "stock-clang", "stock-profdata",
                    "stock-cov", "stock-ld", "create-root", "versions",
                    "profile-runtime", "stock-runtime", "source-stage",
                    "compile", "empty-profile", "zero-export", "actual-link",
                    "actual-execute", "actual-profile", "actual-export",
                    "mismatch", "rejoin", "complete"))
CHILD_LABELS = frozenset(("none", "control", "version-0", "version-1", "version-2",
                          "profile-runtime", "compile-entry", "compile-linked",
                          "compile-omitted", "compile-mismatch", "empty-merge",
                          "empty-show", "zero-entry", "zero-linked", "zero-omitted",
                          "link", "execute", "actual-merge", "actual-export", "mismatch-export"))
DIAGNOSTIC = {}


def phase(name):
    need(name in PHASES)
    DIAGNOSTIC.clear()
    DIAGNOSTIC.update(phase=name, child="none", direct_rc=None,
                      group_absent=False, capture_closed=False, stdout=None, stderr=None)


def diagnostic(state):
    need(state in ("HOLD", "UNKNOWN"))
    need(DIAGNOSTIC["phase"] in PHASES and DIAGNOSTIC["child"] in CHILD_LABELS)
    return ("FLITZ_LLVM18_BASELINE_" + state + " no_successor=YES " +
            json.dumps(DIAGNOSTIC, sort_keys=True, separators=(",", ":")))


class Hold(ValueError):
    pass


class Unknown(RuntimeError):
    pass


def need(ok):
    if not ok:
        raise Hold("llvm18-baseline-hold")


def pin(raw):
    return [len(raw), hashlib.sha256(raw).hexdigest()]


def stamp(s):
    return (s.st_dev, s.st_ino, s.st_mode, s.st_nlink, s.st_uid, s.st_gid,
            s.st_size, s.st_ctime_ns, s.st_mtime_ns)


def canonical_name(p):
    p = Path(p)
    need(p.is_absolute() and p.resolve(strict=True) == p)
    for a in p.parents:
        need(stat.S_ISDIR(a.lstat().st_mode))
    return p


def held(p, cap, stock=False):
    p = canonical_name(p)
    s = p.lstat()
    m = stamp(s)
    need(stat.S_ISREG(s.st_mode) and 0 < s.st_size <= cap)
    if stock:
        need(s.st_uid == 0 and not os.access(p, os.W_OK))
    else:
        need(s.st_nlink == 1 and s.st_uid == os.getuid())
    fd = os.open(p, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK | os.O_CLOEXEC)
    def once():
        need(stamp(os.fstat(fd)) == m and os.lseek(fd, 0, os.SEEK_SET) == 0)
        h = hashlib.sha256()
        out = bytearray() if not stock else None
        left = s.st_size
        while left:
            chunk = os.read(fd, min(left, 65536))
            need(bool(chunk))
            h.update(chunk)
            if out is not None:
                out.extend(chunk)
            left -= len(chunk)
        need(not os.read(fd, 1) and stamp(os.fstat(fd)) == stamp(p.lstat()) == m)
        return [s.st_size, h.hexdigest()], bytes(out) if out is not None else None
    try:
        v = once()
        need(once() == v)
    finally:
        os.close(fd)
    need(stamp(p.lstat()) == m)
    return v, m


def put(p, raw):
    fd = os.open(p, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o400)
    try:
        off = 0
        while off < len(raw):
            n = os.write(fd, raw[off:])
            need(n > 0)
            off += n
    finally:
        os.close(fd)
    need(held(p, CAP)[0][0] == pin(raw))


def parse_lcov(raw, sources, zero=False):
    """Exact simple fixture DA mappings, not guessed executable source lines."""
    need(type(raw) is bytes and 0 < len(raw) <= CAP and raw.endswith(b"\n") and b"\r" not in raw)
    try:
        # Only the literal LF record separator is admitted. ASCII's VT,
        # FF, FS, GS and RS are not source report line terminators.
        lines = raw[:-1].decode("ascii").split("\n")
    except UnicodeError as e:
        raise Hold("llvm18-baseline-encoding") from e
    result = {}
    i = 0
    while i < len(lines):
        line = lines[i]
        need(line.startswith("SF:"))
        name = line[3:]
        need(name in sources and name not in result)
        i += 1
        # LLVM18 renders the function summary even with -skip-functions.
        # Each admitted invented C translation unit has exactly one function.
        # No function summary is inferred from source text or physical lines.
        need(i + 1 < len(lines) and lines[i] == "FNF:1" and
             lines[i + 1] in ("FNH:0", "FNH:1"))
        function_hit = int(lines[i + 1][-1])
        need(not zero or function_hit == 0)
        i += 2
        counts = {}
        last = 0
        while i < len(lines) and lines[i].startswith("DA:"):
            m = re.fullmatch(r"DA:([1-9][0-9]{0,5}),(0|[1-9][0-9]{0,9})", lines[i])
            need(m is not None)
            n, count = map(int, m.groups())
            need(last < n <= sources[name] and (not zero or count == 0))
            last = n
            counts[n] = count
            i += 1
        need(bool(counts) and i + 2 < len(lines))
        # One function per fixture file: a nonzero mapped line requires an
        # executed function, and an executed function maps at least one hit.
        need(function_hit == int(any(v > 0 for v in counts.values())))
        need(lines[i:i+3] == [f"LF:{len(counts)}", f"LH:{sum(v > 0 for v in counts.values())}",
                              "end_of_record"])
        result[name] = counts
        i += 3
    need(set(result) == set(sources))
    return result


def verify_empty_show(raw):
    need(raw == EMPTY_SHOW)


def verify_mismatched_map(rc, err, observed, actual):
    need(type(rc) is int and rc == 0 and err == b"warning: 1 functions have mismatched data\n" and
         observed == actual)


def union_fixture(baselines, actual, paths):
    need(set(baselines) == set(paths) and set(actual) == set(paths[:2]))
    need(all(row and all(v == 0 for v in row.values()) for row in baselines.values()))
    for p in paths[:2]:
        need(set(actual[p]) == set(baselines[p]))
    entry, linked, omitted = paths
    need(actual[entry].get(3) == 1 and actual[linked].get(3) == 1 and
         actual[linked].get(4) == 0 and {3, 4} <= set(baselines[omitted]))
    need(any(v == 0 for v in actual[linked].values()))
    return dict(baselines, **actual)


def tool_identity(name):
    p = Path(name)
    canon = p.resolve(strict=True)
    need(str(canon).startswith(("/usr/lib/llvm-18/", "/usr/bin/")))
    a = p.lstat()
    need(a.st_uid == 0 and not os.access(canon, os.W_OK))
    for parent in canon.parents:
        s = parent.lstat()
        need(stat.S_ISDIR(s.st_mode) and s.st_uid == 0 and s.st_mode & 0o022 == 0)
    value, m = held(canon, STOCK_CAP, stock=True)
    return {"role": name, "canonical": str(canon), "alias": stamp(a),
            "mark": m, "pin": value[0]}


def capacity(p):
    free = shutil.disk_usage(p).free
    mem = int(next(l for l in Path("/proc/meminfo").read_text().splitlines()
                   if l.startswith("MemAvailable:")).split()[1])
    need(free >= 12 * 1024**3 and mem >= 8 * 1024**2)


def limits():
    for kind, cap in ((resource.RLIMIT_AS, 2 << 30), (resource.RLIMIT_CPU, 30),
                      (resource.RLIMIT_FSIZE, 16 << 20), (resource.RLIMIT_CORE, 0)):
        old = resource.getrlimit(kind)
        for prior in old:
            if prior != resource.RLIM_INFINITY:
                cap = min(cap, prior)
        resource.setrlimit(kind, (cap, cap))


def run(root, label, argv, env, allow_refusal=False):
    """Only original direct natural close admits captures; no signal/retry on UNKNOWN."""
    need(label in CHILD_LABELS and label != "none")
    DIAGNOSTIC.update(child=label, direct_rc=None, group_absent=False,
                      capture_closed=False, stdout=None, stderr=None)
    if argv[0] not in (CLANG, PROFDATA, COV, LD, str(root / "actual")):
        raise Hold("llvm18-command")
    capacity(root)
    out = root / (label + ".stdout")
    err = root / (label + ".stderr")
    # A partial capture creation/identity failure is sticky: retain any
    # original slots and make no child, capture contact or successor attempt.
    fds = []
    initial = []
    try:
        for path in (out, err):
            fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
            fds.append(fd)
            s = os.fstat(fd)
            need(stat.S_ISREG(s.st_mode) and s.st_nlink == 1 and
                 s.st_size == 0 and s.st_uid == os.getuid() and stamp(path.lstat()) == stamp(s))
            initial.append(stamp(s))
    except BaseException as e:
        raise Unknown("capture-open") from e
    try:
        p = subprocess.Popen(argv, stdin=subprocess.DEVNULL, stdout=fds[0], stderr=fds[1],
                             env=env, cwd=root, start_new_session=True, preexec_fn=limits)
    except BaseException as e:
        raise Unknown("launch") from e
    try:
        rc = p.wait(timeout=45)
        if type(rc) is not int or not -255 <= rc <= 255:
            raise Unknown("direct-result")
        DIAGNOSTIC["direct_rc"] = rc
    except BaseException as e:
        raise Unknown("wait") from e
    try:
        os.killpg(p.pid, 0)
    except ProcessLookupError:
        DIAGNOSTIC["group_absent"] = True
    except BaseException as e:
        raise Unknown("group-probe") from e
    else:
        raise Unknown("group")
    try:
        for fd in fds:
            os.close(fd)
        captures = []
        for i, pth in enumerate((out, err)):
            s = pth.lstat()
            need(stamp(s)[:6] == initial[i][:6] and s.st_size <= CAP)
            if s.st_size:
                captures.append(held(pth, CAP)[0][1])
            else:
                fd = os.open(pth, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
                try:
                    need(stamp(os.fstat(fd)) == stamp(s) and not os.read(fd, 1) and
                         os.lseek(fd, 0, os.SEEK_SET) == 0 and not os.read(fd, 1))
                finally:
                    os.close(fd)
                need(stamp(pth.lstat()) == stamp(s))
                captures.append(b"")
    except BaseException as e:
        raise Unknown("capture") from e
    DIAGNOSTIC.update(capture_closed=True, stdout=pin(captures[0]), stderr=pin(captures[1]))
    if not allow_refusal:
        need(rc == 0 and not captures[1])
    return rc, *captures


def export(root, label, profile, obj, env, expected, zero=False, mismatch=None):
    args = [COV, "export", "-format=lcov", "-skip-functions", "-skip-branches",
            "-debuginfod=false", "-num-threads=1", "-instr-profile=" + str(profile)]
    args += ["-check-binary-ids", str(obj)]
    if mismatch is not None:
        args += ["-object=" + str(mismatch)]
    rc, out, err = run(root, label, args, env, allow_refusal=mismatch is not None)
    row = parse_lcov(out, expected, zero=zero)
    if mismatch is not None:
        return rc, err, row
    return row


def main(args):
    phase("preflight")
    need(len(args) == 2 and re.fullmatch(r"[0-9a-f]{40}", args[1]))
    base = canonical_name(args[0])
    need(base.parent == canonical_name(os.environ["RUNNER_TEMP"]) and
         base.name.startswith("flitzsound-native-coverage.") and base.is_dir() and
         os.environ.get("RUNNER_ENVIRONMENT") == "github-hosted" and
         os.environ.get("GITHUB_REPOSITORY") == "strmt7/FlitzSound" and
         os.environ.get("GITHUB_SHA") == args[1] == os.environ.get("GITHUB_WORKFLOW_SHA") and
         os.environ.get("GITHUB_RUN_ATTEMPT") == "1")
    phase("capacity")
    capacity(base)
    stock = {}
    for p, name in ((CLANG, "stock-clang"), (PROFDATA, "stock-profdata"),
                    (COV, "stock-cov"), (LD, "stock-ld")):
        phase(name)
        stock[p] = tool_identity(p)
    phase("create-root")
    root = base / "llvm18-zero-baseline"
    root.mkdir(mode=0o700)
    env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "LANG": "C", "HOME": str(root),
           "TMPDIR": str(root)}
    phase("versions")
    for i, tool in enumerate((CLANG, PROFDATA, COV)):
        _, out, _ = run(root, f"version-{i}", [tool, "--version"], env)
        need(re.search(rb"\bversion 18\.1\.3(?:\s|$)", out) is not None)
    phase("profile-runtime")
    _, out, _ = run(root, "profile-runtime", [CLANG, "-print-file-name=libclang_rt.profile-x86_64.a"], env)
    runtime = Path(out.decode("ascii").strip())
    need(runtime.is_absolute() and runtime.name == "libclang_rt.profile-x86_64.a" and
         str(runtime.resolve(strict=True)).startswith("/usr/lib/llvm-18/"))
    phase("stock-runtime")
    stock[str(runtime)] = tool_identity(str(runtime))
    phase("source-stage")
    for name, body in SOURCES.items():
        put(root / name, body)
    put(root / "baseline.proftext", b":fe\n")
    flags = ["-O0", "-g", "-fprofile-instr-generate", "-fcoverage-mapping", "-Wall", "-Wextra", "-Werror"]
    objects = {}
    phase("compile")
    for name in SOURCES:
        obj = root / name.replace(".c", ".o")
        _, out, _ = run(root, "compile-" + name[:-2], [CLANG, *flags, "-c", str(root / name),
                                                       "-o", str(obj)], env)
        need(not out)
        objects[name] = held(obj, CAP)[0][0]
    phase("empty-profile")
    _, out, _ = run(root, "empty-merge", [PROFDATA, "merge", "--failure-mode=any",
                                         "-o", str(root / "baseline.profdata"),
                                         str(root / "baseline.proftext")], env)
    need(not out)
    zero_profile = held(root / "baseline.profdata", CAP)[0][0]
    _, out, _ = run(root, "empty-show", [PROFDATA, "show", "--all-functions", "--counts",
                                        "--binary-ids", str(root / "baseline.profdata")], env)
    verify_empty_show(out)
    phase("zero-export")
    baseline = {}
    names = ("entry.c", "linked.c", "omitted.c")
    paths = tuple(str(root / n) for n in names)
    counts = {str(root / n): len(SOURCES[n].splitlines()) for n in names}
    for name in names:
        p = str(root / name)
        row = export(root, "zero-" + name[:-2], root / "baseline.profdata",
                     root / name.replace(".c", ".o"), env, {p: counts[p]}, zero=True)
        baseline.update(row)
    phase("actual-link")
    _, out, _ = run(root, "link", [CLANG, "-fprofile-instr-generate", "-fuse-ld=/usr/bin/ld",
                                  "-Wl,--build-id=sha1", str(root / "entry.o"), str(root / "linked.o"),
                                  "-o", str(root / "actual")], env)
    need(not out)
    executable = held(root / "actual", 16 << 20)[0][0]
    phase("actual-execute")
    _, out, _ = run(root, "execute", [str(root / "actual")],
                    dict(env, LLVM_PROFILE_FILE=str(root / "actual.profraw")))
    need(not out)
    actual_raw = held(root / "actual.profraw", CAP)[0][0]
    phase("actual-profile")
    _, out, _ = run(root, "actual-merge", [PROFDATA, "merge", "--failure-mode=any",
                                          "-o", str(root / "actual.profdata"),
                                          str(root / "actual.profraw")], env)
    need(not out)
    phase("actual-export")
    actual = export(root, "actual-export", root / "actual.profdata", root / "actual", env,
                    {p: counts[p] for p in paths[:2]})
    merged = union_fixture(baseline, actual, paths)
    phase("mismatch")
    try:
        union_fixture({k: v for k, v in baseline.items() if k != paths[2]}, actual, paths)
    except Hold:
        pass
    else:
        raise Hold("missing-object-accepted")
    # Cross-symbol mismatch is an actual compiler map and actual profile,
    # never a fake DA row. Old LLVM's zero fill is only for unknown function.
    mr, me, mo = export(root, "mismatch-export", root / "actual.profdata", root / "actual",
                        env, {p: counts[p] for p in paths[:2]}, mismatch=root / "mismatch.o")
    verify_mismatched_map(mr, me, mo, actual)
    phase("rejoin")
    for name, body in SOURCES.items():
        need(held(root / name, CAP)[0][0] == pin(body))
        need(held(root / name.replace(".c", ".o"), CAP)[0][0] == objects[name])
    need(held(root / "baseline.proftext", CAP)[0][0] == pin(b":fe\n") and
         held(root / "baseline.profdata", CAP)[0][0] == zero_profile and
         held(root / "actual", 16 << 20)[0][0] == executable and
         held(root / "actual.profraw", CAP)[0][0] == actual_raw)
    need({p: tool_identity(p) for p in stock} == stock)
    result = {"schema": "flitz-llvm18-empty-frontend-baseline-invented-v1", "head": args[1],
              "stock": stock, "actual_prelink_objects": 4, "baseline_files": 3,
              "baseline_zero_lines": sum(len(v) for v in baseline.values()),
              "actual_linked_files": 2, "actual_hit_lines": sum(v > 0 for d in merged.values() for v in d.values()),
              "omitted_zero_lines": len(merged[paths[2]]), "mismatch_refused": True,
              "missing_object_refused": True, "empty_profile": zero_profile,
              "product": False, "provider": False, "network_sandbox": False,
              "whole_tool_runtime_closure_claim": False}
    phase("complete")
    print(json.dumps(result, sort_keys=True, separators=(",", ":")), flush=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main(sys.argv[1:]))
    except Unknown:
        print(diagnostic("UNKNOWN"), file=sys.stderr, flush=True)
        raise SystemExit(79) from None
    except (Hold, OSError, TypeError, KeyError, ValueError, UnicodeError):
        print(diagnostic("HOLD"), file=sys.stderr, flush=True)
        raise SystemExit(78) from None
