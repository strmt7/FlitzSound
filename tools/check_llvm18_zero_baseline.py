"""Qualify LLVM 18 empty FE maps; optional same-event existing CPU objects only."""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re
import resource
import shlex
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
                    "mismatch", "rejoin", "complete", "cpu-preflight", "cpu-source",
                    "cpu-zero-map", "cpu-rejoin", "cpu-artifact"))
CHILD_LABELS = frozenset(("none", "control", "version-0", "version-1", "version-2",
                          "profile-runtime", "compile-entry", "compile-linked",
                          "compile-omitted", "compile-mismatch", "empty-merge",
                          "empty-show", "zero-entry", "zero-linked", "zero-omitted",
                          "link", "execute", "actual-merge", "actual-export", "mismatch-export",
                          *(f"cpu-zero-{i}" for i in range(7))))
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


def held(p, cap, stock=False, expected=None):
    p = canonical_name(p)
    s = p.lstat()
    m = stamp(s)
    # CPU re-joins use the original named mark before opening any body.
    if expected is not None:
        need(m == expected)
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



# Exact configured Linux CPU graph only. Optional shared, GPU, Android and
# research objects have distinct variants; never manufacture zeros for them.
CPU_TUS = {
    "cli/main.cpp": "CMakeFiles/flitzsound.dir/cli/main.cpp.o",
    "core/src/codec.cpp": "CMakeFiles/flitzsound_core.dir/core/src/codec.cpp.o",
    "core/src/flitzsound_c.cpp": "CMakeFiles/flitzsound_core.dir/core/src/flitzsound_c.cpp.o",
    "core/src/wav.cpp": "CMakeFiles/flitzsound_core.dir/core/src/wav.cpp.o",
    "tests/fuzz_decode.cpp": "CMakeFiles/flitzsound_fuzz_smoke.dir/tests/fuzz_decode.cpp.o",
    "tests/test_c_api.c": "CMakeFiles/flitzsound_c_tests.dir/tests/test_c_api.c.o",
    "tests/test_codec.cpp": "CMakeFiles/flitzsound_tests.dir/tests/test_codec.cpp.o",
}
CPU_CLASSES = frozenset(("native-core", "native-cli", "native-test", "native-core-data"))
CPU_OBJECT_CAP = 128 << 20


def strict_json(raw, cap):
    need(type(raw) is bytes and 0 < len(raw) <= cap and b"\0" not in raw)
    def unique(items):
        result = {}
        for k, v in items:
            need(k not in result)
            result[k] = v
        return result
    def bad(_):
        raise Hold("llvm18-cpu-json-constant")
    return json.loads(raw.decode("utf-8", "strict"), object_pairs_hook=unique, parse_constant=bad)


def cpu_compile_db(raw, checkout, build):
    """Treat the compile database as data only, never shell or argv authority."""
    checkout, build = str(checkout), str(build)
    need(checkout.startswith("/") and build.startswith("/") and checkout != build)
    records = strict_json(raw, CAP)
    need(type(records) is list and len(records) == len(CPU_TUS))
    result = {}
    for row in records:
        need(type(row) is dict and set(row) in (
            {"directory", "command", "file"}, {"directory", "command", "file", "output"}) and
            all(type(v) is str and 0 < len(v) <= 32768 and not any(ord(c) < 32 for c in v)
                for v in row.values()) and row["directory"] == build and row["file"].startswith(checkout + "/"))
        source = row["file"][len(checkout)+1:]
        need(source in CPU_TUS and source not in result)
        obj = CPU_TUS[source]
        actual_obj = build + "/" + obj
        if "output" in row:
            need(row["output"] in (obj, actual_obj))
        argv = shlex.split(row["command"], posix=True)
        compiler = CLANG if source.endswith(".c") else "/usr/bin/clang++-18"
        need(len(argv) <= 128 and argv and argv[0] == compiler and
             not any(x.startswith("@") or x in ("|", ";", "&&", "||", ">", "<") for x in argv))
        for flag in ("-fprofile-instr-generate", "-fcoverage-mapping", "-O2", "-g", "-c", "-o"):
            need(argv.count(flag) == 1)
        if not source.endswith(".c"):
            need(argv.count("-std=c++20") == 1)
        need(not any(x in ("-fno-coverage-mapping", "-fno-profile-instr-generate", "-g0") or
                     x.startswith(("-fprofile-use", "-fprofile-instr-use")) or
                     (re.fullmatch(r"-O([0-9sgz]|fast)", x) and x != "-O2") for x in argv))
        for inc in (checkout + "/core/include", build + "/generated"):
            count = argv.count("-I" + inc) + sum(x == "-I" and j+1 < len(argv) and argv[j+1] == inc
                                                for j,x in enumerate(argv))
            need(count == 1)
        ci, oi = argv.index("-c"), argv.index("-o")
        need(ci + 1 < len(argv) and oi + 1 < len(argv) and argv[ci+1] == row["file"] and
             argv[oi+1] in (obj, actual_obj))
        result[source] = {"object": actual_obj, "argv_pin": pin(row["command"].encode("utf-8"))}
    need(set(result) == set(CPU_TUS))
    return result


def cpu_trace_records(raw, known, source_root, zero=False):
    """Actual unique DA rows; LLVM native LF/LH are a separate metric."""
    need(type(raw) is bytes and 0 < len(raw) <= 16 * CAP and raw.endswith(b"\n") and
         b"\r" not in raw and b"\0" not in raw and raw.count(b"\n") <= 1_000_000)
    lines = raw[:-1].decode("ascii").split("\n")
    i, seen, mapped, local_summary, external = 0, set(), {}, {}, 0
    def take(prefix):
        nonlocal i
        need(i < len(lines) and lines[i].startswith(prefix))
        v = lines[i][len(prefix):]
        i += 1
        return v
    def number(v, max_value=1_000_000_000):
        need(re.fullmatch(r"0|[1-9][0-9]{0,19}", v) is not None)
        n = int(v)
        need(n <= max_value)
        return n
    while i < len(lines):
        p = take("SF:")
        need(p.startswith("/") and len(p) <= 1024 and all(32 <= ord(c) <= 126 for c in p) and
             str(Path(p)) == p and ".." not in Path(p).parts and p.casefold() not in seen and len(seen) < 4096)
        seen.add(p.casefold())
        fnf, fnh = number(take("FNF:")), number(take("FNH:"))
        need(fnh <= fnf and (not zero or fnh == 0))
        da, last = [], 0
        while i < len(lines) and lines[i].startswith("DA:"):
            pair = take("DA:").split(",")
            need(len(pair) == 2)
            line, hits = number(pair[0], 1_000_000), number(pair[1], 2**64-1)
            need(last < line and (not zero or hits == 0))
            last = line
            da.append((line, hits))
        lf, lh = number(take("LF:")), number(take("LH:"))
        need(lh <= lf and (not zero or lh == 0) and (bool(da) or lf == 0) and take("end_of_record") == "")
        local_summary[p] = {"functions": {"count": fnf, "covered": fnh}, "lines": {"count": lf, "covered": lh}}
        if p in known:
            need(not da or da[-1][0] <= known[p])
            mapped[p] = {"da": da, "native_lf": lf, "native_fnf": fnf}
        else:
            need(not p.startswith(source_root + "/") and
                 p.startswith(("/usr/include/", "/usr/lib/llvm-18/", "/usr/lib/gcc/")))
            external += 1
    need(bool(seen))
    return mapped, external, local_summary


def cpu_zero_lcov(raw, known, source_root):
    trace, external, _ = cpu_trace_records(raw, known, source_root, zero=True)
    return {p: {"lines": [n for n, _ in row["da"]], "native_lf": row["native_lf"],
                "native_fnf": row["native_fnf"]} for p, row in trace.items()}, external


def cpu_summary_join(raw, seen):
    value = strict_json(raw, 2 * CAP)
    need(type(value) is dict and value.get("type") == "llvm.coverage.json.export" and value.get("version") == "2.0.1" and
         type(value.get("data")) is list and len(value["data"]) == 1)
    rows = value["data"][0]["files"]
    need(type(rows) is list and len(rows) == len(seen))
    joined = {}
    for row in rows:
        need(type(row) is dict and type(row["filename"]) is str and
             row["filename"] not in joined and row["filename"] in seen)
        subset = row["summary"]
        need(type(subset) is dict)
        result = {}
        for metric in ("lines", "functions"):
            v = subset[metric]
            need(type(v) is dict and type(v["count"]) is int and type(v["covered"]) is int and
                 0 <= v["covered"] <= v["count"] <= 1_000_000_000)
            result[metric] = {"count": v["count"], "covered": v["covered"]}
        joined[row["filename"]] = result
    need(joined == seen)


def cpu_merge_measured(union, measured, snap):
    need(type(union) is dict and set(union) == set(snap) and set(measured) <= set(snap))
    selected, lines = [], []
    for path, v in sorted(snap.items()):
        baseline = union[path]
        need(type(baseline) is list and baseline == sorted(set(baseline)) and
             all(type(n) is int and 0 < n <= v["physical"] for n in baseline))
        baseline_set = set(baseline)
        actual_rows = measured.get(path, {"da": []})["da"]
        hits = {}
        last = 0
        for line, count in actual_rows:
            need(type(line) is int and last < line and line in baseline_set and
                 type(count) is int and 0 <= count <= 2**64 - 1)
            hits[line] = count
            last = line
        merged = [[line, hits.get(line, 0)] for line in baseline]
        covered = sum(count > 0 for _, count in merged)
        row = {"path": v["path"], "class": v["class"], "pin": v["pin"], "git": v["git"],
               "physical": v["physical"], "mapped_lines": baseline, "measured_da": len(hits),
               "measured_rows": [[line, hits[line]] for line in sorted(hits)],
               "hit_lines": covered, "only_zero_map": len(baseline) - len(hits),
               "state": "COMPILER_MAPPED" if baseline else "UNMAPPED_IN_CONFIGURED_CPU_VARIANT"}
        selected.append(row)
        if v["class"] in ("native-core", "native-cli", "native-core-data") and merged:
            lines.extend(["TN:", "SF:" + v["path"]])
            lines.extend(f"DA:{line},{count}" for line, count in merged)
            lines.extend([f"LF:{len(merged)}", f"LH:{covered}", "end_of_record"])
    need(bool(lines))
    canonical = ("\n".join(lines)+"\n").encode("ascii")
    need(len(canonical) <= CAP)
    return selected, canonical


def cpu_union_objects(rows, source_keys):
    need(type(rows) is dict and set(rows) == set(CPU_TUS))
    need(type(source_keys) is set and source_keys and all(type(k) is str for k in source_keys))
    result = {k: set() for k in source_keys}
    for _, mapping in rows.items():
        need(type(mapping) is dict and set(mapping) <= source_keys)
        for k, row in mapping.items():
            vals = row["lines"]
            need(type(vals) is list and all(type(v) is int and v > 0 for v in vals) and
                 vals == sorted(set(vals)))
            result[k].update(vals)
    return {k: sorted(v) for k, v in sorted(result.items())}


def cpu_named_path(p):
    p = Path(p)
    need(p.is_absolute() and '..' not in p.parts and len(p.parts) <= 256)
    # Admit ancestor types root-first before leaf lookup; trusted same-job
    # namespace, not general concurrent hostile filesystem protection.
    for a in reversed(p.parents):
        need(stat.S_ISDIR(a.lstat().st_mode))
    return canonical_name(p)


def cpu_object_pin(p, expected=None):
    try:
        p = cpu_named_path(p)
        m = stamp(p.lstat())
        if expected is not None:
            need(type(expected) is dict and set(expected) == {'mark', 'pin'} and m == expected['mark'])
    except (OSError, Hold) as e:
        if expected is not None:
            raise Unknown('cpu-object-original-mark') from e
        raise
    need(stat.S_ISREG(m[2]) and m[3] == 1 and m[4] == os.getuid() and 64 <= m[6] <= CPU_OBJECT_CAP)
    try:
        fd = os.open(p, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK | os.O_CLOEXEC)
    except BaseException as e:
        raise Unknown("cpu-object-open") from e
    def once():
        need(stamp(os.fstat(fd)) == m and os.lseek(fd, 0, os.SEEK_SET) == 0)
        h = hashlib.sha256()
        first = os.read(fd, 64)
        # Exact ELF64 little-endian ET_REL and x86-64, no target execution.
        need(len(first) == 64 and first[:7] == b"\x7fELF\x02\x01\x01" and
             first[16:20] == b"\x01\x00\x3e\x00")
        h.update(first)
        left = m[6] - 64
        while left:
            chunk = os.read(fd, min(left, 65536))
            need(bool(chunk))
            h.update(chunk)
            left -= len(chunk)
        need(not os.read(fd, 1) and stamp(os.fstat(fd)) == stamp(p.lstat()) == m)
        return [m[6], h.hexdigest()]
    try:
        v = once()
        need(once() == v)
    except (OSError, Hold) as e:
        if expected is not None:
            raise Unknown("cpu-object-original-body") from e
        raise
    finally:
        try:
            os.close(fd)
        except BaseException as e:
            raise Unknown("cpu-object-close") from e
    try:
        need(stamp(p.lstat()) == m)
    except BaseException as e:
        raise Unknown("cpu-object-rejoin") from e
    result = {"mark": m, "pin": v}
    if expected is not None and result != expected:
        raise Unknown("cpu-object-original-pin")
    return result


def cpu_read_known(p, cap, expected=None):
    # Exact original marker check occurs inside held before os.open, then
    # the same marker is joined to fstat before/after each bounded read.
    try:
        return held(cpu_named_path(p), cap, expected=expected)
    except (OSError, Hold) as e:
        raise Unknown("cpu-named-file") from e


def cpu_new_dir(p):
    p = Path(p)
    parent = cpu_named_path(p.parent)
    need(parent == p.parent and stat.S_ISDIR(parent.lstat().st_mode) and not p.exists() and not p.is_symlink())
    try:
        p.mkdir(mode=0o700)
        m = stamp(p.lstat())
        need(cpu_named_path(p) == p and stat.S_ISDIR(m[2]) and stat.S_IMODE(m[2]) == 0o700 and
             m[4] == os.getuid() and stamp(p.lstat()) == m and not list(p.iterdir()))
    except BaseException as e:
        raise Unknown("cpu-directory-birth") from e
    return m


def cpu_new_file(p, raw):
    p = Path(p)
    need(type(raw) is bytes and 0 < len(raw) <= CAP and cpu_named_path(p.parent) == p.parent and
         not p.exists() and not p.is_symlink())
    fd = None
    try:
        fd = os.open(p, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o400)
        initial = stamp(os.fstat(fd))
        need(stat.S_ISREG(initial[2]) and initial[3] == 1 and initial[4] == os.getuid() and
             initial[6] == 0 and stamp(p.lstat()) == initial)
        off = 0
        while off < len(raw):
            n = os.write(fd, raw[off:])
            need(type(n) is int and 0 < n <= len(raw) - off)
            off += n
        final = stamp(os.fstat(fd))
        need(final[:6] == initial[:6] and final[6] == len(raw) and stamp(p.lstat()) == final)
    except BaseException as e:
        # Keep any acquired slot in this failed process; no close/reopen
        # or successor before immutable original custody is established.
        raise Unknown("cpu-file-birth") from e
    try:
        os.close(fd)
        need(cpu_read_known(p, CAP, final) == ((pin(raw), raw), final))
    except BaseException as e:
        raise Unknown("cpu-file-close-or-rejoin") from e
    return final


def cpu_publish(artifact, raw, canonical):
    m = cpu_new_dir(artifact)
    try:
        records = {}
        for name, body in (("observation.json", raw), ("coverage.lcov", canonical)):
            records[name] = cpu_new_file(artifact / name, body)
        need(stamp(artifact.lstat())[:6] == m[:6] and
             {p.name for p in artifact.iterdir()} == set(records))
        for name, body in (("observation.json", raw), ("coverage.lcov", canonical)):
            need(cpu_read_known(artifact / name, CAP, records[name]) == ((pin(body), body), records[name]))
        need(stamp(artifact.lstat())[:6] == m[:6])
    except BaseException as e:
        # No retry, rollback, output marker or successor on uncertain
        # directory/file birth, write, close or readback.
        raise Unknown("cpu-artifact-custody") from e


def cpu_tracked_blob_pins(raw):
    need(type(raw) is bytes and 0 < len(raw) <= CAP and raw.endswith(b"\0"))
    out = {}
    for rec in raw[:-1].split(b"\0"):
        m = re.fullmatch(rb"(100644|100755) ([0-9a-f]{40}) 0\t([ -~]{1,1024})", rec)
        need(m is not None)
        _, digest, name = m.groups()
        p = name.decode("ascii")
        need("\\" not in p and not p.startswith("/") and all(q not in ("", ".", "..") for q in p.split("/"))
             and p not in out)
        out[p] = digest.decode("ascii")
    need(0 < len(out) <= 4096)
    return out


def cpu_build_config(checkout, build, stage_raw, cache_raw, generated_mark, expected=None):
    tracked = cpu_tracked_blob_pins(stage_raw)
    config = {}
    for logical in ("CMakeLists.txt", "VERSION", "core/include/flitzsound/version.hpp.in"):
        original = None if expected is None else expected[logical]["mark"]
        (ph, body), mark = cpu_read_known(checkout / logical, CAP, original)
        git = hashlib.sha1(f"blob {len(body)}\0".encode() + body).hexdigest()
        need(body and git == tracked[logical] and b"\0" not in body)
        config[logical] = {"pin": ph, "git": git, "mark": mark, "body": body}
    version = config["VERSION"]["body"].decode("ascii").strip()
    need(re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", version) is not None)
    generated = config["core/include/flitzsound/version.hpp.in"]["body"]
    for k, v in zip(("PROJECT_VERSION", "PROJECT_VERSION_MAJOR", "PROJECT_VERSION_MINOR",
                     "PROJECT_VERSION_PATCH"), (version,*version.split("."))):
        token = ("@" + k + "@").encode("ascii")
        need(generated.count(token) == 1)
        generated = generated.replace(token, v.encode("ascii"))
    (_, actual), _ = cpu_read_known(build / "generated/flitzsound/version.hpp", CAP, generated_mark)
    need(generated == actual)
    cpu_cache_contract(cache_raw)
    return {p:{k:v for k,v in row.items() if k != "body"} for p,row in config.items()}


def cpu_cache_contract(raw):
    need(type(raw) is bytes and 0 < len(raw) <= CAP and raw.endswith(b"\n") and b"\0" not in raw)
    expected = {
        "CMAKE_BUILD_TYPE": "Debug", "CMAKE_EXPORT_COMPILE_COMMANDS": "ON",
        "CMAKE_C_COMPILER": CLANG, "CMAKE_CXX_COMPILER": "/usr/bin/clang++-18",
        "CMAKE_C_FLAGS": "-fprofile-instr-generate -fcoverage-mapping",
        "CMAKE_CXX_FLAGS": "-fprofile-instr-generate -fcoverage-mapping",
        "CMAKE_C_FLAGS_DEBUG": "-O2 -g", "CMAKE_CXX_FLAGS_DEBUG": "-O2 -g",
        "CMAKE_EXE_LINKER_FLAGS": "-fprofile-instr-generate -Wl,--build-id=sha1",
        "FLITZSOUND_BUILD_GPU": "OFF", "FLITZSOUND_BUILD_SHARED": "OFF",
        "FLITZSOUND_BUILD_CLI": "ON", "FLITZSOUND_BUILD_TESTS": "ON",
    }
    got = {}
    for line in raw.decode("utf-8","strict").split("\n"):
        m = re.fullmatch(r"([A-Z][A-Z0-9_]*):([A-Z]+)=(.*)", line)
        if m is None or m[1] not in expected:
            continue
        key, kind, value = m.groups()
        need(key not in got and kind in ("BOOL", "STRING", "FILEPATH", "UNINITIALIZED") and
             value == expected[key])
        got[key] = value
    need(got == expected)


def cpu_source_snapshot(checkout, build, manifest_raw, stage_raw, expected=None):
    tracked = cpu_tracked_blob_pins(stage_raw)
    manifest = strict_json(manifest_raw, CAP)
    need(type(manifest) is dict and set(manifest) == {"schema", "roles"} and
         manifest["schema"] == "flitzsound-source-inventory-v1" and type(manifest["roles"]) is list)
    roles = {}
    for r in manifest["roles"]:
        need(type(r) is dict and set(r) == {"path", "class"} and type(r["class"]) is str and
             type(r["path"]) is str and r["path"] in tracked and r["path"] not in roles)
        roles[r["path"]] = r["class"]
    selected = {k: v for k, v in roles.items() if v in CPU_CLASSES}
    # Exact current configured scope. Any future new host TU or data class
    # requires explicit source roster revision, not accidental exclusion.
    need(len(selected) == 19 and
         {k for k in selected if k.endswith((".c", ".cpp"))} == set(CPU_TUS))
    snapshot = {}
    for logical, kind in sorted(selected.items()):
        p = checkout / logical
        original = None if expected is None else expected[str(p)]["mark"]
        (ph, body), mark = cpu_read_known(p, 32 << 20, original)
        git = hashlib.sha1(f"blob {len(body)}\0".encode() + body).hexdigest()
        need(git == tracked[logical] and body and b"\0" not in body)
        snapshot[str(p)] = {"path": logical, "class": kind, "pin": ph,
                            "git": git, "physical": body.count(b"\n") + int(not body.endswith(b"\n")), "mark": mark}
    p = build / "generated/flitzsound/version.hpp"
    original = None if expected is None else expected[str(p)]["mark"]
    (ph, body), mark = cpu_read_known(p, CAP, original)
    need(body and b"\0" not in body)
    snapshot[str(p)] = {"path": "generated/flitzsound/version.hpp", "class": "generated-build-header",
                        "pin": ph, "git": None, "physical": body.count(b"\n") + int(not body.endswith(b"\n")), "mark": mark}
    return snapshot


def cpu_manifest_gaps(manifest_raw):
    # Explicit, per-role outside-variant dispositions are not executable-line
    # zeros. The inventory includes UI/configuration/data classes separately.
    classes = {
        "python-maintained": "MAINTAINED_OTHER_RUNTIME",
        "native-research": "MAINTAINED_OTHER_NATIVE_VARIANT",
        "windows-managed": "MAINTAINED_OTHER_RUNTIME",
        "android-kotlin": "MAINTAINED_OTHER_RUNTIME",
        "native-gpu": "MAINTAINED_OTHER_NATIVE_VARIANT",
        "native-shader": "MAINTAINED_SHADER_MAPPING_UNQUALIFIED",
        "android-jni": "MAINTAINED_OTHER_NATIVE_VARIANT",
        "powershell-maintained": "MAINTAINED_OTHER_RUNTIME",
        "managed-analysis-tool": "MAINTAINED_OTHER_RUNTIME",
        "windows-xaml": "UI_MAPPING_UNQUALIFIED",
        "android-xml": "UI_OR_CONFIG_MAPPING_UNQUALIFIED",
        "python-test": "TEST_OTHER_RUNTIME",
        "windows-test": "TEST_OTHER_RUNTIME",
        "android-test": "TEST_OTHER_RUNTIME",
        "host-jvm-jni-test": "TEST_OTHER_RUNTIME",
        "native-gpu-test": "TEST_OTHER_NATIVE_VARIANT",
        "build-config": "BUILD_LOGIC_OR_CONFIG_NOT_MAPPED",
        "workflow-config": "WORKFLOW_LOGIC_NOT_MAPPED",
        "native-generated-shader": "GENERATED_SHADER_NOT_SOURCE_COUNT",
        "native-generated-template": "GEN_TEMPLATE_NOT_SOURCE_COUNT",
        "handoff-excluded": "NONMAINTAINED_HANDOFF_METADATA_ONLY",
    }
    value = strict_json(manifest_raw, CAP)
    out = []
    for row in value["roles"]:
        kind = row["class"]
        if kind in CPU_CLASSES:
            continue
        need(kind in classes)
        out.append({"path":row["path"],"class":kind,"state":classes[kind],"mapped_lines":None})
    return out


def cpu_prelink_main(args):
    phase("cpu-preflight")
    need(len(args) == 3 and re.fullmatch(r"[0-9a-f]{40}", args[1]) and
         re.fullmatch(r"[0-9a-f]{64}", args[2]))
    base = canonical_name(args[0])
    checkout = canonical_name(os.environ["GITHUB_WORKSPACE"])
    build = canonical_name(base / "build")
    need(base.parent == canonical_name(os.environ["RUNNER_TEMP"]) and
         base.name.startswith("flitzsound-native-coverage.") and base.is_dir() and build.is_dir() and
         os.environ.get("RUNNER_ENVIRONMENT") == "github-hosted" and
         os.environ.get("GITHUB_REPOSITORY") == "strmt7/FlitzSound" and
         os.environ.get("GITHUB_SHA") == args[1] == os.environ.get("GITHUB_WORKFLOW_SHA") and
         os.environ.get("GITHUB_RUN_ATTEMPT") == "1")
    run_id = os.environ.get("GITHUB_RUN_ID", "")
    need(re.fullmatch(r"[1-9][0-9]{0,19}", run_id) is not None)
    artifact = base.parent / ("flitzsound-native-cpu-prelink-" + run_id + "-1")
    need(not artifact.exists() and not artifact.is_symlink())
    phase("cpu-source")
    actor_path = checkout / "tools/check_llvm18_zero_baseline.py"
    need(Path(__file__) == actor_path)
    (actor_pin, actor_body), actor_mark = cpu_read_known(actor_path, CAP)
    need(actor_pin[1] == args[2])
    actor_git = hashlib.sha1(f"blob {len(actor_body)}\0".encode() + actor_body).hexdigest()
    del actor_body
    mp = checkout / "tools/coverage_inventory.json"
    db = build / "compile_commands.json"
    cache = build / "CMakeCache.txt"
    idx = base / "tracked-index"
    (manifest_pin, manifest_raw), manifest_mark = cpu_read_known(mp, CAP)
    (db_pin, db_raw), db_mark = cpu_read_known(db, CAP)
    (cache_pin, cache_raw), cache_mark = cpu_read_known(cache, CAP)
    (idx_pin, idx_raw), idx_mark = cpu_read_known(idx, CAP)
    need(cpu_tracked_blob_pins(idx_raw)[str(actor_path.relative_to(checkout))] == actor_git)
    mp_measured = base / "raw-native.lcov"
    mp_summary = base / "summary.json"
    mp_profile = base / "current.profdata"
    (measured_pin, measured_raw), measured_mark = cpu_read_known(mp_measured, 16 * CAP)
    (summary_pin, summary_raw), summary_mark = cpu_read_known(mp_summary, 2 * CAP)
    (profile_ref, _profile_body), profile_mark = cpu_read_known(mp_profile, 32 * CAP)
    del _profile_body
    compiled = cpu_compile_db(db_raw, checkout, build)
    snap = cpu_source_snapshot(checkout, build, manifest_raw, idx_raw)
    generated_mark = snap[str(build / 'generated/flitzsound/version.hpp')]['mark']
    config = cpu_build_config(checkout, build, idx_raw, cache_raw, generated_mark)
    bounds = {k: v["physical"] for k, v in snap.items()}
    measured, measured_external, measured_summary = cpu_trace_records(measured_raw, bounds, str(checkout))
    cpu_summary_join(summary_raw, measured_summary)
    objects = {k: cpu_object_pin(v["object"]) for k, v in sorted(compiled.items())}
    phase("capacity")
    capacity(base)
    stock = {p: tool_identity(p) for p in (PROFDATA, COV)}
    root = base / "llvm18-cpu-prelink"
    cpu_new_dir(root)
    env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "LANG": "C", "HOME": str(root), "TMPDIR": str(root)}
    phase("versions")
    for j, p in enumerate((PROFDATA, COV), 1):
        _, out, _ = run(root, f"version-{j}", [p, "--version"], env)
        need(re.search(rb"\bversion 18\.1\.3(?:\s|$)", out) is not None)
    phase("empty-profile")
    cpu_new_file(root / "baseline.proftext", b":fe\n")
    _, out, _ = run(root, "empty-merge", [PROFDATA, "merge", "--failure-mode=any",
                                         "-o", str(root / "baseline.profdata"),
                                         str(root / "baseline.proftext")], env)
    need(not out)
    (zero_profile, _zero_body), zero_mark = cpu_read_known(root / "baseline.profdata", CAP)
    del _zero_body
    _, out, _ = run(root, "empty-show", [PROFDATA, "show", "--all-functions", "--counts",
                                        "--binary-ids", str(root / "baseline.profdata")], env)
    verify_empty_show(out)
    phase("cpu-zero-map")
    rows, evidence = {}, []
    for j, (source, v) in enumerate(sorted(compiled.items())):
        p = v["object"]
        need(cpu_object_pin(p, objects[source]) == objects[source] and
             cpu_read_known(root / "baseline.profdata", CAP, zero_mark)[0][0] == zero_profile)
        args0 = [COV, "export", "-format=lcov", "-skip-functions", "-skip-branches",
                 "-debuginfod=false", "-num-threads=1", "-check-binary-ids",
                 "-instr-profile=" + str(root / "baseline.profdata"), p]
        _, out, _ = run(root, f"cpu-zero-{j}", args0, env)
        mapped, outside = cpu_zero_lcov(out, bounds, str(checkout))
        own = str(checkout / source)
        need(own in mapped and mapped[own]["lines"] and cpu_object_pin(p, objects[source]) == objects[source])
        rows[source] = mapped
        evidence.append({"source": source, "object": objects[source], "command_pin": v["argv_pin"],
                         "lcov_pin": pin(out), "mapped_files": len(mapped), "outside_files": outside,
                         "native_lf_by_source": {snap[k]["path"]: row["native_lf"] for k, row in mapped.items()}})
    union = cpu_union_objects(rows, set(snap))
    selected, canonical = cpu_merge_measured(union, measured, snap)
    phase("cpu-rejoin")
    try:
        need(cpu_read_known(actor_path, CAP, actor_mark)[0][0] == actor_pin and
             cpu_read_known(mp, CAP, manifest_mark) == ((manifest_pin, manifest_raw), manifest_mark) and
             cpu_read_known(db, CAP, db_mark) == ((db_pin, db_raw), db_mark) and
             cpu_read_known(idx, CAP, idx_mark) == ((idx_pin, idx_raw), idx_mark) and
             cpu_read_known(cache, CAP, cache_mark) == ((cache_pin, cache_raw), cache_mark) and
             cpu_build_config(checkout, build, idx_raw, cache_raw, generated_mark, config) == config and
             cpu_read_known(mp_measured, 16 * CAP, measured_mark) == ((measured_pin, measured_raw), measured_mark) and
             cpu_read_known(mp_summary, 2 * CAP, summary_mark) == ((summary_pin, summary_raw), summary_mark) and
             cpu_read_known(mp_profile, 32 * CAP, profile_mark)[0][0] == profile_ref and
             cpu_source_snapshot(checkout, build, manifest_raw, idx_raw, snap) == snap and
             {k: cpu_object_pin(v["object"], objects[k]) for k, v in sorted(compiled.items())} == objects and
             {p: tool_identity(p) for p in stock} == stock and
             cpu_read_known(root / "baseline.profdata", CAP, zero_mark)[0][0] == zero_profile)
    except (OSError, Hold) as e:
        raise Unknown("cpu-original-rejoin") from e
    result = {"schema": "flitz-llvm18-current-configured-cpu-prelink-measured-union-v1", "head": args[1], "run": run_id, "attempt": 1,
              "lane": "linux-clang18-debug-O2-core-cli-test-GPU-OFF-shared-OFF",
              "source": selected, "outside_variant": cpu_manifest_gaps(manifest_raw),
              "objects": evidence, "empty_profile": zero_profile,
              "actor": {"pin": actor_pin, "git": actor_git},
              "manifest": manifest_pin, "index": idx_pin, "compile_db": db_pin,
              "cmake_cache": cache_pin, "build_config": config,
              "measured_lcov": measured_pin, "measured_summary": summary_pin,
              "measured_native_counts": {snap[k]["path"]: measured_summary[k] for k in measured},
              "profile": profile_ref, "measured_external_rows": measured_external,
              "canonical_maintained_lcov": pin(canonical),
              "observed_hit_lines": sum(x["hit_lines"] for x in selected),
              "target_reexecution": False, "provider": False,
              "whole_project": False, "cross_variant_equivalence": False, "branch_union": False}
    raw = (json.dumps(result, sort_keys=True, separators=(",", ":"), ensure_ascii=True) + "\n").encode()
    phase("cpu-artifact")
    cpu_publish(artifact, raw, canonical)
    phase("complete")
    by_class = {}
    for row in selected:
        c = by_class.setdefault(row["class"], {"roles": 0, "mapped": 0, "mapped_lines": 0, "hit_lines": 0, "zero_only_lines": 0})
        c["roles"] += 1
        c["mapped"] += bool(row["mapped_lines"])
        c["mapped_lines"] += len(row["mapped_lines"])
        c["hit_lines"] += row["hit_lines"]
        c["zero_only_lines"] += row["only_zero_map"]
    print(json.dumps({"schema": result["schema"], "head": args[1], "run": run_id, "attempt": 1, "actual_objects": len(objects),
                      "by_class": by_class, "observation": pin(raw), "canonical_maintained_lcov": pin(canonical),
                      "target_reexecution": False, "provider": False, "whole_project": False,
                      "branch_union": False},
                     sort_keys=True, separators=(",", ":")), flush=True)
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(cpu_prelink_main(sys.argv[2:]) if sys.argv[1:2] == ['--cpu-prelink'] else main(sys.argv[1:]))
    except Unknown:
        print(diagnostic("UNKNOWN"), file=sys.stderr, flush=True)
        raise SystemExit(79) from None
    except (Hold, OSError, TypeError, KeyError, ValueError, UnicodeError):
        print(diagnostic("HOLD"), file=sys.stderr, flush=True)
        raise SystemExit(78) from None
