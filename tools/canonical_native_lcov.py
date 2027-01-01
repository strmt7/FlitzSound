"""Normalize exact LLVM 18 line records without crediting unrelated files.

LLVM's reported function-group line summary and unique per-file DA rows can
differ. Keep both; the provider file contains only unique maintained native
line observations from this same profile/binary union. No carryforward.
"""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re
import stat
import sys

from check_native_coverage import (HEAD_RE, MANIFEST, METRICS, Hold, absolute, coverage_report,
                                   decode_json, manifest_roles, need, number, read_held,
                                   relpath, summary, wire)

MAX_WIRE = 16 * 1024 * 1024
MAX_LINE = 1_000_000
MAX_HIT = 2 ** 64 - 1
UPLOAD_CLASSES = frozenset(("native-core", "native-core-data", "native-cli"))
DEC = re.compile(r"(?:0|[1-9][0-9]{0,19})\Z")
SHA256 = re.compile(r"[0-9a-f]{64}\Z")


def integer(text, cap):
    need(type(text) is str and DEC.fullmatch(text), "lcov-integer")
    count = int(text)
    need(count <= cap, "lcov-integer")
    return count


def parse_lcov(raw):
    """Only LLVM 18.1.3 export -format=lcov -skip-functions -skip-branches."""
    need(type(raw) is bytes and 0 < len(raw) <= MAX_WIRE and raw.endswith(b"\n")
         and b"\r" not in raw and b"\0" not in raw, "lcov-wire")
    need(raw.count(b"\n") <= MAX_LINE, "lcov-record-count")
    try:
        lines = raw.decode("ascii")[:-1].split("\n")
    except UnicodeDecodeError as e:
        raise Hold("lcov-ascii") from e
    result, identities = {}, set()
    i = 0

    def take(prefix):
        nonlocal i
        need(i < len(lines) and lines[i].startswith(prefix), "lcov-record")
        value = lines[i][len(prefix):]
        i += 1
        return value

    while i < len(lines):
        need(len(result) < 4096, "lcov-file-count")
        path = absolute(take("SF:"))
        need(path.casefold() not in identities, "lcov-duplicate-file")
        identities.add(path.casefold())
        fnf, fnh = integer(take("FNF:"), MAX_LINE), integer(take("FNH:"), MAX_LINE)
        need(fnh <= fnf, "lcov-function-range")
        da, last = [], 0
        while i < len(lines) and lines[i].startswith("DA:"):
            pair = take("DA:").split(",")
            need(len(pair) == 2, "lcov-da")
            line, hits = integer(pair[0], MAX_LINE), integer(pair[1], MAX_HIT)
            need(line > last, "lcov-line-order")
            da.append((line, hits))
            last = line
        lf, lh = integer(take("LF:"), 1_000_000_000), integer(take("LH:"), 1_000_000_000)
        need(lh <= lf and (bool(da) or lf == 0), "lcov-line-range")
        need(take("end_of_record") == "", "lcov-end")
        result[path] = {"functions": {"count": fnf, "covered": fnh},
                        "native_lines": {"count": lf, "covered": lh}, "da": da}
    need(bool(result), "lcov-empty")
    return result


def uploaded_source_paths(report):
    return {x["path"] for x in report["rows"] if x["state"] == "MAPPED"
            and x["class"] in UPLOAD_CLASSES}


def source_scalar(value):
    need(type(value) is dict and set(value) == {"bytes", "sha256", "line_count"}
         and type(value["bytes"]) is int and 0 < value["bytes"] <= MAX_WIRE
         and type(value["sha256"]) is str and SHA256.fullmatch(value["sha256"])
         and type(value["line_count"]) is int and 0 < value["line_count"] <= min(MAX_LINE, value["bytes"]),
         "source-scalar")


def canonicalize(manifest_raw, tracked_wire, summary_raw, lcov_raw, source_root,
                 generated_header, head, source_info):
    roles = manifest_roles(manifest_raw, tracked_wire)
    root = absolute(source_root)
    report = coverage_report(summary_raw, roles, root, generated_header, head)
    rows = decode_json(summary_raw, 2_097_152)["data"][0]["files"]
    local = {x["filename"]: summary(x["summary"]) for x in rows}
    trace = parse_lcov(lcov_raw)
    need(set(trace) == set(local), "lcov-summary-roster")
    for path, value in trace.items():
        need(value["functions"] == local[path]["functions"] and
             value["native_lines"] == local[path]["lines"], "lcov-summary-counts")
    eligible = uploaded_source_paths(report)
    need(type(source_info) is dict and set(source_info) == eligible and bool(eligible), "source-roster")
    for p in eligible:
        source_scalar(source_info[p])
    need(sum(source_info[p]["bytes"] for p in eligible) <= 64 * 1024 * 1024, "source-total-cap")
    lines, observed, zero_map, discrepancies = [], [], [], []
    for path in sorted(eligible):
        relpath(path)
        v = source_info[path]
        raw = trace[root + "/" + path]
        da = raw["da"]
        need(not da or da[-1][0] <= v["line_count"], "lcov-source-line-bound")
        if not da:
            zero_map.append(path)
            continue
        count, hit = len(da), sum(x[1] > 0 for x in da)
        actual = {"count": count, "covered": hit}
        if raw["native_lines"] != actual:
            discrepancies.append(path)
        # Snapshot the validated scalar; a later caller mutation cannot change this receipt.
        observed.append({"path": path, "class": roles[path], "source": dict(v),
                         "unique_lines": actual, "native_lines": raw["native_lines"],
                         "native_functions": raw["functions"]})
        lines.extend(["TN:", "SF:" + path])
        lines.extend(f"DA:{line},{hits}" for line, hits in da)
        lines.extend([f"LF:{count}", f"LH:{hit}", "end_of_record"])
    need(observed and sum(x["unique_lines"]["covered"] for x in observed) > 0,
         "lcov-no-hit")
    canonical = ("\n".join(lines) + "\n").encode("ascii")
    need(len(canonical) <= MAX_WIRE, "lcov-output-cap")
    receipt = {"schema": "flitzsound-native-line-provider-receipt-v1", "head": head,
               "lane": "linux-clang18-quick-core-c-api-fuzz-cli",
               "coverage_mode": "line-only-unique-da", "branches_uploaded": False,
               "functions_uploaded": False, "carryforward": False,
               "wholeProjectPercentage": None, "upload": False,
               "manifestSHA256": hashlib.sha256(manifest_raw).hexdigest(),
               "trackedSHA256": hashlib.sha256(tracked_wire).hexdigest(),
               "nativeSummarySHA256": hashlib.sha256(summary_raw).hexdigest(),
               "rawLcovSHA256": hashlib.sha256(lcov_raw).hexdigest(),
               "reportSHA256": hashlib.sha256(canonical).hexdigest(),
               "reportBytes": len(canonical), "sourceRoleCounts": report["classes"],
               "native_summary_discrepant_files": discrepancies,
               "mappedZeroUniqueLines": zero_map,
               "outsideRepoMappedRows": report["outsideRepoMappedRows"],
               "files": observed,
               "totals": {"lines": sum(x["unique_lines"]["count"] for x in observed),
                          "lines_hit": sum(x["unique_lines"]["covered"] for x in observed),
                          "branches": None, "functions": None}}
    return canonical, receipt


ARTIFACT_NAMES = frozenset(("coverage.lcov", "coverage.receipt.json", "native-summary-report.json"))
ARTIFACT_LCOV_CAP = 8 * 1024 * 1024
ARTIFACT_JSON_CAP = 512 * 1024
RUN_ID = re.compile(r"[1-9][0-9]{0,19}\Z")
LANE = "linux-clang18-quick-core-c-api-fuzz-cli"
MUTATION = False


def canonical_obj(raw, cap):
    value = decode_json(raw, cap)
    need(type(value) is dict and wire(value) == raw, "artifact-json")
    return value


def mapped_counts(v):
    need(type(v) is dict and set(v) == set(METRICS), "report-metric-roster")
    for row in v.values():
        need(type(row) is dict and set(row) == {"count", "covered"}
             and number(row["covered"]) <= number(row["count"]), "report-metric")


def validate_report(raw, manifest_raw, tracked_wire, head):
    r = canonical_obj(raw, ARTIFACT_JSON_CAP)
    roles = manifest_roles(manifest_raw, tracked_wire)
    need(set(r) == {"schema", "head", "lane", "wholeProjectPercentage", "profileScope", "classes",
                    "generatedHeaderCounts", "outsideRepoMappedRows", "rows", "manifestSHA256",
                    "trackedSHA256"}
         and r["schema"] == "flitzsound-host-native-coverage-v1" and r["head"] == head
         and r["lane"] == LANE and r["wholeProjectPercentage"] is None
         and r["profileScope"] == "same-job-LLVM-summary-only"
         and r["manifestSHA256"] == hashlib.sha256(manifest_raw).hexdigest()
         and r["trackedSHA256"] == hashlib.sha256(tracked_wire).hexdigest(), "report-identity")
    need(type(r["rows"]) is list and len(r["rows"]) == len(roles), "report-roster")
    classes = {}
    for (path, kind), row in zip(roles.items(), r["rows"]):
        need(type(row) is dict and set(row) == {"path", "class", "state", "counts"}
             and row["path"] == path and row["class"] == kind
             and row["state"] in ("MAPPED", "UNMEASURED"), "report-row")
        c = classes.setdefault(kind, {"roles": 0, "mapped": 0, "unmeasured": 0})
        c["roles"] += 1
        if row["state"] == "MAPPED":
            need(kind in UPLOAD_CLASSES or kind == "native-test", "report-mapped-class")
            mapped_counts(row["counts"])
            c["mapped"] += 1
        else:
            need(row["counts"] is None, "report-unmeasured")
            c["unmeasured"] += 1
    need(r["classes"] == classes and all(type(v) is int for c in r["classes"].values()
                                        for v in c.values()), "report-classes")
    number(r["outsideRepoMappedRows"])
    if r["generatedHeaderCounts"] is not None:
        mapped_counts(r["generatedHeaderCounts"])
    required = {p for p, k in roles.items() if k in UPLOAD_CLASSES | {"native-test"}
                and p.endswith((".cpp", ".c"))}
    need(required and required <= {v["path"] for v in r["rows"] if v["state"] == "MAPPED"},
         "report-tu-roster")
    return r


def parse_canonical(raw):
    need(type(raw) is bytes and 0 < len(raw) <= ARTIFACT_LCOV_CAP and raw.endswith(b"\n")
         and b"\r" not in raw and b"\0" not in raw and raw.count(b"\n") <= MAX_LINE,
         "canonical-wire")
    try:
        parts = raw.decode("ascii")[:-1].split("\n")
    except UnicodeDecodeError as e:
        raise Hold("canonical-ascii") from e
    result, identities, i, last_path = {}, set(), 0, ""
    def take(prefix):
        nonlocal i
        need(i < len(parts) and parts[i].startswith(prefix), "canonical-record")
        value = parts[i][len(prefix):]
        i += 1
        return value
    while i < len(parts):
        need(len(result) < 4096 and take("TN:") == "", "canonical-tn")
        path = relpath(take("SF:"))
        need(path > last_path and path.casefold() not in identities,
             "canonical-order")
        last_path = path
        identities.add(path.casefold())
        da, last = [], 0
        while i < len(parts) and parts[i].startswith("DA:"):
            pair = take("DA:").split(",")
            need(len(pair) == 2, "canonical-da")
            line, hits = integer(pair[0], MAX_LINE), integer(pair[1], MAX_HIT)
            need(line > last, "canonical-line")
            last = line
            da.append((line, hits))
        need(da and integer(take("LF:"), MAX_LINE) == len(da)
             and integer(take("LH:"), MAX_LINE) == sum(v > 0 for _, v in da)
             and take("end_of_record") == "", "canonical-pricing")
        result[path] = da
    need(result and sum(v > 0 for da in result.values() for _, v in da) > 0, "canonical-empty")
    return result


def run_identity(head, run, attempt):
    need(type(head) is str and HEAD_RE.fullmatch(head) and type(run) is str
         and RUN_ID.fullmatch(run) and type(attempt) is int and attempt == 1, "run-identity")
    return {"id": run, "attempt": attempt, "job": "native-cpu"}


def validate_artifact(canonical, receipt_raw, report_raw, manifest_raw, tracked_wire,
                      head, run, attempt, source_info):
    report = validate_report(report_raw, manifest_raw, tracked_wire, head)
    r = canonical_obj(receipt_raw, ARTIFACT_JSON_CAP)
    keys = {"schema", "head", "lane", "coverage_mode", "branches_uploaded", "functions_uploaded",
            "carryforward", "wholeProjectPercentage", "upload", "manifestSHA256", "trackedSHA256",
            "nativeSummarySHA256", "rawLcovSHA256", "reportSHA256", "reportBytes",
            "sourceRoleCounts", "native_summary_discrepant_files", "mappedZeroUniqueLines",
            "outsideRepoMappedRows", "files", "totals", "run", "producer_state",
            "nativeSummaryReportSHA256"}
    need(set(r) == keys and r["schema"] == "flitzsound-native-line-provider-receipt-v1"
         and r["head"] == head and r["lane"] == LANE and r["coverage_mode"] == "line-only-unique-da"
         and r["producer_state"] == "CAPTURE_COMPLETE" and r["run"] == run_identity(head, run, attempt)
         and type(r["run"]["attempt"]) is int and r["wholeProjectPercentage"] is None
         and all(r[k] is False for k in ("branches_uploaded", "functions_uploaded", "carryforward", "upload")),
         "artifact-identity")
    need(r["manifestSHA256"] == report["manifestSHA256"]
         and r["trackedSHA256"] == report["trackedSHA256"]
         and r["nativeSummaryReportSHA256"] == hashlib.sha256(report_raw).hexdigest()
         and r["reportSHA256"] == hashlib.sha256(canonical).hexdigest()
         and type(r["reportBytes"]) is int and r["reportBytes"] == len(canonical)
         and all(type(r[k]) is str and SHA256.fullmatch(r[k]) for k in ("nativeSummarySHA256", "rawLcovSHA256"))
         and r["sourceRoleCounts"] == report["classes"]
         and type(r["outsideRepoMappedRows"]) is int
         and r["outsideRepoMappedRows"] == report["outsideRepoMappedRows"], "artifact-digest")
    need(all(type(v) is int for c in r["sourceRoleCounts"].values() for v in c.values()),
         "artifact-role-type")
    trace = parse_canonical(canonical)
    eligible = uploaded_source_paths(report)
    need(type(source_info) is dict and set(source_info) == eligible, "artifact-source-roster")
    for p in eligible:
        source_scalar(source_info[p])
    need(sum(v["bytes"] for v in source_info.values()) <= 64 * 1024 * 1024, "artifact-source-cap")
    zero = r["mappedZeroUniqueLines"]
    need(type(zero) is list and all(type(p) is str for p in zero) and zero == sorted(set(zero))
         and set(trace).isdisjoint(zero) and set(trace) | set(zero) == eligible, "artifact-file-roster")
    mapped = {v["path"]: v for v in report["rows"] if v["path"] in eligible}
    need(all(mapped[p]["counts"]["lines"] == {"count": 0, "covered": 0} for p in zero),
         "artifact-zero-map")
    expected = []
    for path, da in trace.items():
        local = mapped[path]
        v = source_info[path]
        need(da[-1][0] <= v["line_count"], "artifact-line-bound")
        expected.append({"path": path, "class": local["class"], "source": v,
                         "unique_lines": {"count": len(da), "covered": sum(h > 0 for _, h in da)},
                         "native_lines": local["counts"]["lines"],
                         "native_functions": local["counts"]["functions"]})
    need(r["files"] == expected and type(r["files"]) is list, "artifact-file-details")
    for row in r["files"]:
        source_scalar(row["source"])
        for k in ("unique_lines", "native_lines", "native_functions"):
            need(all(type(v) is int for v in row[k].values()), "artifact-count-type")
    need(r["native_summary_discrepant_files"] ==
         [x["path"] for x in expected if x["unique_lines"] != x["native_lines"]], "artifact-discrepancies")
    totals = {"lines": sum(len(da) for da in trace.values()),
              "lines_hit": sum(h > 0 for da in trace.values() for _, h in da),
              "branches": None, "functions": None}
    need(r["totals"] == totals and type(r["totals"]["lines"]) is type(r["totals"]["lines_hit"]) is int,
         "artifact-totals")
    return r, report


def source_info_at(root, report):
    result, remaining = {}, 64 * 1024 * 1024
    for name in sorted(uploaded_source_paths(report)):
        body = read_held(root + "/" + relpath(name), min(MAX_WIRE, remaining))
        remaining -= len(body)
        need(body and b"\0" not in body and b"\r" not in body.replace(b"\r\n", b""), "native-source-text")
        count = body.count(b"\n") + int(not body.endswith(b"\n"))
        result[name] = {"bytes": len(body), "sha256": hashlib.sha256(body).hexdigest(),
                        "line_count": count}
    need(sum(v["bytes"] for v in result.values()) <= 64 * 1024 * 1024, "native-source-total")
    return result


def create_held(path, body, cap):
    global MUTATION
    p = Path(absolute(path))
    need(type(body) is bytes and 0 < len(body) <= cap, "publication-extent")
    MUTATION = True
    fd = os.open(p, os.O_CREAT | os.O_EXCL | os.O_RDWR | os.O_NOFOLLOW | os.O_CLOEXEC, 0o400)
    def mark(s):
        return (s.st_dev, s.st_ino, s.st_mode, s.st_nlink, s.st_uid, s.st_gid,
                s.st_size, s.st_ctime_ns, s.st_mtime_ns)
    try:
        initial = mark(os.fstat(fd))
        need(initial == mark(p.lstat()) and stat.S_ISREG(initial[2])
             and initial[3] == 1 and initial[4] == os.getuid() and initial[6] == 0,
             "publication-initial")
        pos = 0
        while pos < len(body):
            n = os.write(fd, body[pos:pos + 65536])
            need(n > 0, "publication-write")
            pos += n
        os.fsync(fd)
        final = mark(os.fstat(fd))
        need(final[:6] == initial[:6] and final[6] == len(body) and final == mark(p.lstat()),
             "publication-final")
        for _ in range(2):
            pos = 0
            while pos < len(body):
                data = os.pread(fd, min(65536, len(body) - pos), pos)
                need(data and data == body[pos:pos + len(data)], "publication-read")
                pos += len(data)
            need(os.pread(fd, 1, pos) == b"" and mark(os.fstat(fd)) == final == mark(p.lstat()),
                 "publication-repeat")
    finally:
        os.close(fd)
    need(mark(p.lstat()) == final and read_held(path, cap) == body, "publication-close")


def environment(root, head, run, attempt, job, directory):
    run_identity(head, run, attempt)
    env = os.environ
    need(env.get("GITHUB_REPOSITORY") == "strmt7/FlitzSound"
         and env.get("GITHUB_REPOSITORY_ID") == "1496313846"
         and env.get("GITHUB_EVENT_NAME") == "push" and env.get("GITHUB_REF") == "refs/heads/main"
         and env.get("GITHUB_SHA") == env.get("GITHUB_WORKFLOW_SHA") == head
         and env.get("GITHUB_RUN_ID") == run and env.get("GITHUB_RUN_ATTEMPT") == str(attempt)
         and env.get("RUNNER_ENVIRONMENT") == "github-hosted" and env.get("GITHUB_JOB") == job
         and absolute(root) == env.get("GITHUB_WORKSPACE"), "hosted-event")
    label = "upload" if job == "native-cpu" else "download"
    need(absolute(directory) == absolute(env.get("RUNNER_TEMP")) +
         f"/flitzsound-native-coverage-{label}-{run}-{attempt}", "artifact-directory")
    p = Path(directory)
    m = p.lstat()
    need(stat.S_ISDIR(m.st_mode) and stat.S_IMODE(m.st_mode) == 0o700 and m.st_uid == os.getuid()
         and p.resolve(strict=True) == p, "artifact-directory")
    return p


def scalar(r, report, state):
    eligible = uploaded_source_paths(report)
    local = {k: {"count": 0, "covered": 0} for k in METRICS}
    for v in report["rows"]:
        if v["path"] in eligible:
            for k, row in v["counts"].items():
                local[k]["count"] += row["count"]
                local[k]["covered"] += row["covered"]
    return {"state": state, "head": r["head"], "run": r["run"], "provider": False,
            "reportSHA256": r["reportSHA256"], "reportBytes": r["reportBytes"],
            "nativeSummaryReportSHA256": r["nativeSummaryReportSHA256"],
            "sourceRoleCounts": report["classes"], "locallyMappedMaintainedFiles": len(eligible),
            "providerEligibleFiles": len(r["files"]), "uniqueLines": r["totals"],
            "nativeGroupedMetrics": local, "nativeSummaryDiscrepantCount": len(r["native_summary_discrepant_files"]),
            "wholeProjectPercentage": None}


def main(args):
    need(args and args[0] in ("produce", "verify"), "argv")
    if args[0] == "produce":
        need(len(args) == 12, "argv")
        _, manifest, tracked, exported, raw_lcov, native_report, root, generated, head, run, at, directory = args
        attempt = integer(at, 1)
        p = environment(root, head, run, attempt, "native-cpu", directory)
        need(not any(p.iterdir()) and manifest == root + "/" + MANIFEST, "producer-directory")
        paths = {manifest: 131072, tracked: 524288, exported: 2097152, raw_lcov: MAX_WIRE,
                 native_report: ARTIFACT_JSON_CAP}
        need(len(paths) == 5, "producer-paths")
        inp = {q: read_held(q, cap) for q, cap in paths.items()}
        m, t, s, l, report_raw = (inp[q] for q in (manifest, tracked, exported, raw_lcov, native_report))
        report = validate_report(report_raw, m, t, head)
        recomputed = coverage_report(s, manifest_roles(m, t), root, generated, head)
        recomputed["manifestSHA256"] = hashlib.sha256(m).hexdigest()
        recomputed["trackedSHA256"] = hashlib.sha256(t).hexdigest()
        need(wire(recomputed) == report_raw, "producer-native-summary")
        source_info = source_info_at(root, report)
        canonical, r = canonicalize(m, t, s, l, root, generated, head, source_info)
        r.update({"run": run_identity(head, run, attempt), "producer_state": "CAPTURE_COMPLETE",
                  "nativeSummaryReportSHA256": hashlib.sha256(report_raw).hexdigest()})
        receipt_raw = wire(r)
        validate_artifact(canonical, receipt_raw, report_raw, m, t, head, run, attempt, source_info)
        need({q: read_held(q, cap) for q, cap in paths.items()} == inp
             and source_info_at(root, report) == source_info, "producer-prejoin")
        for name, body, cap in (("coverage.lcov", canonical, ARTIFACT_LCOV_CAP),
                                ("native-summary-report.json", report_raw, ARTIFACT_JSON_CAP),
                                ("coverage.receipt.json", receipt_raw, ARTIFACT_JSON_CAP)):
            create_held(str(p / name), body, cap)
        need({q: read_held(q, cap) for q, cap in paths.items()} == inp
             and source_info_at(root, report) == source_info and {x.name for x in p.iterdir()} == ARTIFACT_NAMES,
             "producer-postjoin")
        print(wire(scalar(r, report, "SOUND_NATIVE_COVERAGE_ARTIFACT_READY")).decode().strip(), flush=True)
    else:
        need(len(args) == 8, "argv")
        _, manifest, tracked, root, head, run, at, directory = args
        attempt = integer(at, 1)
        p = environment(root, head, run, attempt, "native-upload", directory)
        need({x.name for x in p.iterdir()} == ARTIFACT_NAMES and manifest == root + "/" + MANIFEST,
             "upload-roster")
        paths = {manifest: 131072, tracked: 524288, str(p / "coverage.lcov"): ARTIFACT_LCOV_CAP,
                 str(p / "coverage.receipt.json"): ARTIFACT_JSON_CAP,
                 str(p / "native-summary-report.json"): ARTIFACT_JSON_CAP}
        need(len(paths) == 5, "upload-paths")
        inp = {q: read_held(q, cap) for q, cap in paths.items()}
        m, t, canonical, receipt_raw, report_raw = (inp[q] for q in paths)
        report = validate_report(report_raw, m, t, head)
        info = source_info_at(root, report)
        r, report = validate_artifact(canonical, receipt_raw, report_raw, m, t, head, run, attempt, info)
        need({q: read_held(q, cap) for q, cap in paths.items()} == inp
             and source_info_at(root, report) == info and {x.name for x in p.iterdir()} == ARTIFACT_NAMES,
             "upload-postjoin")
        print(wire(scalar(r, report, "SOUND_NATIVE_COVERAGE_UPLOAD_READY")).decode().strip(), flush=True)
    return 0


if __name__ == "__main__":
    try:
        result = main(sys.argv[1:])
    except BaseException:
        print("SOUND_COVERAGE_ARTIFACT_UNKNOWN" if MUTATION else "SOUND_COVERAGE_ARTIFACT_HOLD", file=sys.stderr)
        result = 79 if MUTATION else 78
    raise SystemExit(result)
