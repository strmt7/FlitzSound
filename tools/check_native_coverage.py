"""Exact source-role census and LLVM 18.1.3 summary-only coverage reader.

This reports per-file mapped counts and explicit missing roles. It never
interprets an absent map as zero coverage or combines different languages.
"""
from __future__ import annotations

import hashlib
import json
import math
import os
from pathlib import Path, PurePosixPath
import re
import stat
import sys

MANIFEST = "tools/coverage_inventory.json"
SUFFIXES = frozenset((".cpp", ".hpp", ".c", ".h", ".comp", ".cs", ".xaml",
                      ".kt", ".kts", ".java", ".csproj", ".xml", ".appxmanifest", ".manifest",
                      ".bat", ".properties", ".py", ".ps1", ".yml", ".yaml", ".in"))
METRICS = ("lines", "functions", "instantiations", "regions", "branches", "mcdc")
HOST_CLASSES = frozenset(("native-core", "native-core-data", "native-cli", "native-test"))
PATH_RE = re.compile(r"[ -~]{1,1024}\Z")
HEAD_RE = re.compile(r"[0-9a-f]{40}\Z")


class Hold(ValueError):
    pass


def need(ok, label):
    if not ok:
        raise Hold(label)


def relpath(p):
    need(type(p) is str and PATH_RE.fullmatch(p) and "\\" not in p, "path")
    parts = p.split("/")
    need(all(x not in ("", ".", "..") for x in parts), "path")
    return p


def absolute(p):
    need(type(p) is str and p.startswith("/") and p != "/", "absolute")
    relpath(p[1:])
    return p


def classify(p):
    relpath(p)
    name = p.rsplit("/", 1)[-1]
    if p.casefold().startswith("tools/ci/nuget_assets_evidence/"):
        nuget_assets = {
            "tools/ci/nuget_assets_evidence/FlitzSoundNuGetAssets.cs": "managed-analysis-tool",
            "tools/ci/nuget_assets_evidence/FlitzSoundNuGetAssetsControls.cs": "windows-test",
        }
        need(p in nuget_assets, "unclassified-nuget-assets-evidence-role")
        return nuget_assets[p]
    if p.casefold().startswith("tools/ci/managed_pdb_neutral/"):
        managed_pdb = {
            "tools/ci/managed_pdb_neutral/NuGet.Config": "build-config",
            "tools/ci/managed_pdb_neutral/alpha/Alpha.cs": "windows-test",
            "tools/ci/managed_pdb_neutral/alpha/FlitzPdbAlpha.csproj": "build-config",
            "tools/ci/managed_pdb_neutral/analyzer/FixtureMain.cs": "windows-test",
            "tools/ci/managed_pdb_neutral/analyzer/FlitzPdbNeutral.csproj": "build-config",
            "tools/ci/managed_pdb_neutral/analyzer/PortablePdbBaseline.cs": "managed-analysis-tool",
            "tools/ci/managed_pdb_neutral/beta/Beta.cs": "windows-test",
            "tools/ci/managed_pdb_neutral/beta/FlitzPdbBeta.csproj": "build-config",
            "tools/ci/managed_pdb_neutral/global.json": "build-config",
        }
        need(p in managed_pdb, "unclassified-managed-pdb-role")
        return managed_pdb[p]
    if p in (MANIFEST, ".github/codecov.yml", ".github/dependabot.yml", ".gitattributes",
             "tools/ci/flitz_python_static_roles.json",
             "tools/release/source_release_policy.json"):
        return "build-config"
    if PurePosixPath(p).suffix not in SUFFIXES and name not in ("CMakeLists.txt", "gradlew"):
        return None
    if p.startswith("handoff/"):
        return "handoff-excluded"
    if p == "tests/test_gpu.cpp":
        return "native-gpu-test"
    if p.startswith("tests/") and PurePosixPath(p).suffix in (".cpp", ".c", ".h", ".hpp"):
        return "native-test"
    if p.startswith("core/"):
        if name == "version.hpp.in":
            return "native-generated-template"
        if name in ("correction_table.hpp", "cross_localmax_table.hpp",
                    "enhanced_tables.hpp", "mode3_tables.hpp", "learned_table_id.hpp"):
            return "native-core-data"
        return "native-core"
    if p.startswith("cli/"):
        return "native-cli"
    if p.startswith("gpu/"):
        if name.endswith("_spv.h"):
            return "native-generated-shader"
        if name.endswith(".comp"):
            return "native-shader"
        return "native-gpu"
    if p.endswith(".py"):
        if name.startswith("test_") or name.endswith("_test.py"):
            return "python-test"
        return "python-maintained"
    if p.startswith("tools/") and name.endswith(".ps1"):
        return "powershell-maintained"
    if p.startswith("tools/") and PurePosixPath(p).suffix in (".cpp", ".hpp", ".c", ".h"):
        return "native-research"
    if p.startswith("apps/windows/") and name.endswith(".cs"):
        return "windows-test" if any(part in p for part in
            ("/FlitzSound.App.Tests/", "/FlitzSound.NativeMetadata.Tests/")) else "windows-managed"
    if p == "tests/host-jni/com/flitzsound/app/FlitzSoundNative.java":
        return "host-jvm-jni-test"
    if p.startswith("apps/windows/") and name.endswith(".xaml"):
        return "windows-xaml"
    if p.startswith("apps/android/") and name.endswith(".kt"):
        return "android-test" if "/src/test/" in p else "android-kotlin"
    if p.startswith("apps/android/") and name.endswith(".cpp"):
        return "android-jni"
    if p.startswith("apps/android/") and name.endswith(".xml"):
        return "android-xml"
    if p.startswith(".github/workflows/"):
        return "workflow-config"
    if name in ("CMakeLists.txt", "gradlew") or PurePosixPath(p).suffix in (
            ".kts", ".csproj", ".xml", ".appxmanifest", ".manifest", ".bat", ".properties"):
        return "build-config"
    raise Hold("unclassified-source")


def unique_object(items):
    result = {}
    for k, v in items:
        need(k not in result, "duplicate-json")
        result[k] = v
    return result


def finite_float(s):
    v = float(s)
    need(math.isfinite(v), "nonfinite")
    return v


def reject_constant(_):
    raise Hold("nonfinite")


def decode_json(raw, cap):
    need(type(raw) is bytes and 0 < len(raw) <= cap, "json-extent")
    try:
        return json.loads(raw.decode("utf-8"), object_pairs_hook=unique_object,
                          parse_constant=reject_constant, parse_float=finite_float)
    except (UnicodeDecodeError, json.JSONDecodeError, RecursionError, OverflowError) as e:
        raise Hold("json") from e


def tracked_roles(wire):
    need(type(wire) is bytes and 0 < len(wire) <= 524288 and wire.endswith(b"\0"), "tracked-wire")
    need(wire.count(b"\0") <= 8192, "tracked-count")
    try:
        paths = [relpath(p.decode("ascii")) for p in wire[:-1].split(b"\0")]
    except UnicodeDecodeError as e:
        raise Hold("tracked-ascii") from e
    need(len(paths) == len(set(paths)) == len({p.casefold() for p in paths}), "tracked-duplicate")
    return {p: k for p in sorted(paths) if (k := classify(p)) is not None}


def manifest_roles(raw, wire):
    obj = decode_json(raw, 131072)
    need(type(obj) is dict and set(obj) == {"schema", "roles"} and
         obj["schema"] == "flitzsound-source-inventory-v1" and type(obj["roles"]) is list,
         "manifest")
    expected = tracked_roles(wire)
    need(obj["roles"] == [{"path": p, "class": k} for p, k in expected.items()],
         "manifest-roster")
    return expected


def number(v):
    need(type(v) is int and 0 <= v <= 1_000_000_000, "metric-integer")
    return v


def summary(obj):
    need(type(obj) is dict and set(obj) == set(METRICS), "summary-roster")
    result = {}
    for name in METRICS:
        row = obj[name]
        extra = {"notcovered"} if name in ("regions", "branches", "mcdc") else set()
        need(type(row) is dict and set(row) == {"count", "covered", "percent"} | extra, "metric-roster")
        count, covered = number(row["count"]), number(row["covered"])
        need(covered <= count, "metric-range")
        pc = row["percent"]
        need(type(pc) in (float, int) and math.isfinite(pc) and 0 <= pc <= 100, "metric-percent")
        if count:
            need(abs(pc - (100 * covered / count)) <= 0.0001, "metric-percent")
        if extra:
            need(number(row["notcovered"]) == count - covered, "metric-notcovered")
        result[name] = {"covered": covered, "count": count}
    return result


def coverage_report(raw, roles, source_root, generated_header, head):
    root, generated = absolute(source_root), absolute(generated_header)
    need(not generated.startswith(root + "/") and HEAD_RE.fullmatch(head), "authority")
    obj = decode_json(raw, 2_097_152)
    need(type(obj) is dict and set(obj) == {"type", "version", "data"} and
         obj["type"] == "llvm.coverage.json.export" and obj["version"] == "2.0.1" and
         type(obj["data"]) is list and len(obj["data"]) == 1, "export-schema")
    datum = obj["data"][0]
    need(type(datum) is dict and set(datum) == {"files", "totals"} and
         type(datum["files"]) is list and 0 < len(datum["files"]) <= 4096, "export-files")
    summary(datum["totals"])  # Validate the wire; never use tool totals as whole-project evidence.
    mapped, seen, outside = {}, set(), 0
    generated_row = None
    for row in datum["files"]:
        need(type(row) is dict and set(row) == {"filename", "summary"}, "file-row")
        filename = absolute(row["filename"])
        identity = filename.casefold()
        need(identity not in seen, "file-duplicate")
        seen.add(identity)
        counts = summary(row["summary"])
        if filename == generated:
            generated_row = counts
        elif filename.startswith(root + "/"):
            relative = relpath(filename[len(root) + 1:])
            need(relative in roles and roles[relative] in HOST_CLASSES, "unexpected-source")
            need(relative not in mapped, "file-duplicate")
            mapped[relative] = counts
        else:
            outside += 1  # System/external rows not credited to the repo, no raw path emitted.
    required = {p for p in roles if roles[p] in HOST_CLASSES and
                PurePosixPath(p).suffix in (".cpp", ".c")}
    need(required and required <= set(mapped), "host-tu-roster")
    rows = []
    classes = {}
    for path, kind in roles.items():
        seen_row = path in mapped
        classes.setdefault(kind, {"roles": 0, "mapped": 0, "unmeasured": 0})
        c = classes[kind]
        c["roles"] += 1
        c["mapped" if seen_row else "unmeasured"] += 1
        rows.append({"path": path, "class": kind, "state": "MAPPED" if seen_row else "UNMEASURED",
                     "counts": mapped.get(path)})
    return {"schema": "flitzsound-host-native-coverage-v1", "head": head,
            "lane": "linux-clang18-quick-core-c-api-fuzz-cli",
            "wholeProjectPercentage": None, "profileScope": "same-job-LLVM-summary-only",
            "classes": classes, "generatedHeaderCounts": generated_row,
            "outsideRepoMappedRows": outside, "rows": rows}


def read_held(path, cap):
    p = Path(absolute(path))
    parents = tuple(reversed(p.parents))
    def mark(s):
        return (s.st_dev, s.st_ino, s.st_mode, s.st_nlink, s.st_uid, s.st_gid,
                s.st_size, s.st_mtime_ns, s.st_ctime_ns)
    def lineage():
        result = []
        for parent in parents:
            s = parent.lstat()
            need(stat.S_ISDIR(s.st_mode), "ancestor")
            result.append((s.st_dev, s.st_ino, s.st_mode, s.st_uid, s.st_gid))
        return result
    ancestry = lineage()
    before = p.lstat()
    need(stat.S_ISREG(before.st_mode) and before.st_nlink == 1 and
         0 <= before.st_size <= cap, "file-type")
    stamp = mark(before)
    fd = os.open(p, os.O_RDONLY | os.O_NONBLOCK | os.O_NOFOLLOW | os.O_CLOEXEC)
    try:
        def body():
            need(mark(os.fstat(fd)) == stamp, "file-mark")
            need(os.lseek(fd, 0, os.SEEK_SET) == 0, "file-seek")
            b = bytearray()
            while len(b) < before.st_size:
                part = os.read(fd, min(before.st_size - len(b), 65536))
                need(bool(part), "file-short")
                b.extend(part)
            need(os.read(fd, 1) == b"", "file-extra")
            need(mark(os.fstat(fd)) == mark(p.lstat()) == stamp and lineage() == ancestry, "file-join")
            return bytes(b)
        need(mark(os.fstat(fd)) == stamp and lineage() == ancestry, "file-prejoin")
        raw = body()
        need(body() == raw, "file-repeat")
    finally:
        os.close(fd)
    need(mark(p.lstat()) == stamp and lineage() == ancestry, "file-closejoin")
    return raw


def wire(value):
    return json.dumps(value, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
                      allow_nan=False).encode("ascii") + b"\n"


def main(args):
    need(len(args) == 6, "argv")
    manifest, tracked, exported, root, generated, head = args
    need(absolute(manifest) == absolute(root) + "/" + MANIFEST, "manifest-path")
    meta = read_held(manifest, 131072)
    tracked_raw = read_held(tracked, 524288)
    roles = manifest_roles(meta, tracked_raw)
    report = coverage_report(read_held(exported, 2_097_152), roles, root, generated, head)
    report["manifestSHA256"] = hashlib.sha256(meta).hexdigest()
    report["trackedSHA256"] = hashlib.sha256(tracked_raw).hexdigest()
    sys.stdout.buffer.write(wire(report))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main(sys.argv[1:]))
    except (Hold, OSError, TypeError, KeyError, ValueError, OverflowError):
        print("SOUND_NATIVE_COVERAGE_HOLD", file=sys.stderr)
        raise SystemExit(78) from None
