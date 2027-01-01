#!/usr/bin/env python3
"""Cross-field validator for the validation-87 draft + pins.

JSON Schema (bench/corpus-public.schema.draft.json) encodes the frozen
conditionals and per-track rules (wave392 D2); this validator adds the
rules schema cannot express and is the freeze gate:
  manifest: uniqueness (id/path/distributed/pcm), recomputed
    bucket/cluster_key/stratum/archival subset, per-source counts,
    fetch consistency, pcm_bytes arithmetic, frozen => no nulls /
    draft fields / blockers.
  pins: every row has exact argv+thread+container+timeout+scope (D3),
    manual-only ids absent from pins, https-only urls unless a
    recorded http_exception exists (G6), unresolved rows refuse
    freeze (G5), frozen => url/sha256/licence/binary/version_output
    all present and argv_verified.
Exit 0 = structurally valid draft (or frozen, with --require-frozen);
exit 1 = list of errors. Draft nulls are reported as blockers, not
errors, unless --require-frozen."""
import argparse, hashlib, ipaddress, json, re, sys
from collections import Counter
from pathlib import Path
from urllib.parse import urlsplit

HERE = Path(__file__).resolve().parent
BENCH = HERE.parent / "bench"
QUOTAS = {"primary-16bit-44-48-stereo": 14, "24bit-88-96-stereo": 6,
          "24bit-44-48-stereo": 1, "mono": 5, "lossy-sourced": 2}
SEED = b"flitzsound-validation87-archival-v1"


def expected_stratum(t):
    if t["kind"] == "lossy-sourced":
        return "lossy-sourced"
    if t["channels"] == 1:
        return "mono"
    if t["channels"] != 2:
        return None
    if t["bits"] == 16 and t["sample_rate"] in (44100, 48000):
        return "primary-16bit-44-48-stereo"
    if t["bits"] == 24 and t["sample_rate"] in (44100, 48000):
        return "24bit-44-48-stereo"
    if t["bits"] == 24 and t["sample_rate"] in (88200, 96000):
        return "24bit-88-96-stereo"
    return None


def bucket(performer):
    return int(hashlib.sha256(
        performer.strip().lower().encode()).hexdigest()[:8], 16) % 100


def archival_expected(tracks):
    out = {}
    for st, quota in QUOTAS.items():
        cand = sorted((t for t in tracks if t["stratum"] == st),
                      key=lambda t: hashlib.sha256(
                          SEED + b"\x00" + t["id"].encode()).hexdigest())
        seen, rank = set(), 0
        for t in cand:
            # Match the canonical performer identity used by the split and
            # cluster_key checks; spelling aliases cannot count as new clusters.
            key = t["cluster"].strip().lower()
            if key in seen:
                continue
            seen.add(key); rank += 1
            if rank <= quota:
                out[t["id"]] = rank
    return out


def validate_manifest(m, require_frozen, errors, blockers):
    tracks = m.get("tracks", [])
    if len(tracks) != 87:
        errors.append(f"tracks: {len(tracks)} != 87")
    for field in ("id", "path", "distributed_sha256"):
        vals = [t.get(field) for t in tracks]
        if len(set(vals)) != len(vals):
            errors.append(f"duplicate {field}")
    pcm = [t["pcm_sha256"] for t in tracks if t.get("pcm_sha256")]
    if len(set(pcm)) != len(pcm):
        errors.append("duplicate pcm_sha256")
    exp_arch = archival_expected(tracks)
    for t in tracks:
        tid = t.get("id", "?")
        if t.get("split") != "validation":
            errors.append(f"{tid}: split != validation")
        if not (60 <= t.get("split_bucket", -1) <= 79):
            errors.append(f"{tid}: split_bucket outside 60-79")
        if bucket(t["performer"]) != t["split_bucket"]:
            errors.append(f"{tid}: split_bucket does not recompute")
        if hashlib.sha256(t["performer"].strip().lower().encode()
                          ).hexdigest() != t["cluster_key"]:
            errors.append(f"{tid}: cluster_key does not recompute")
        if t["cluster"] != t["performer"]:
            errors.append(f"{tid}: cluster != performer")
        if expected_stratum(t) != t["stratum"]:
            errors.append(f"{tid}: stratum {t['stratum']} != expected "
                          f"{expected_stratum(t)}")
        if t["wasted_bits"] != 0:
            errors.append(f"{tid}: wasted_bits != 0")
        if t["path"] != tid + ".wav":
            errors.append(f"{tid}: path != id + .wav")
        if t["archival_subset"] != (tid in exp_arch) or \
                t["archival_rank_in_stratum"] != exp_arch.get(tid):
            errors.append(f"{tid}: archival flag/rank != recomputed subset")
        f = t["fetch"]
        if f["type"] == "direct" and set(f) != {"type"}:
            errors.append(f"{tid}: direct fetch carries archive fields")
        if f["type"] == "archive-member" and \
                not str(f.get("archive_url", "")).startswith("https://"):
            errors.append(f"{tid}: archive_url not https")
        if t.get("frames") and t.get("pcm_bytes"):
            want = t["frames"] * t["channels"] * t["bits"] // 8
            if t["pcm_bytes"] != want:
                errors.append(f"{tid}: pcm_bytes {t['pcm_bytes']} != {want}")
        for k in ("frames", "pcm_sha256", "canonical_identity_sha256",
                  "pcm_bytes", "licence_evidence"):
            if t.get(k) is None:
                blockers.append(f"{tid}: {k} null")
        if f["type"] == "archive-member":
            for k in ("member_path", "archive_sha256"):
                if f.get(k) is None:
                    blockers.append(f"{tid}: fetch.{k} null (B3)")
    per = Counter(t["source_manifest"] for t in tracks)
    declared = m["split_rule"]["validation_rows_per_source"]
    for name, n in declared.items():
        if per.get(name, 0) != n:
            errors.append(f"per-source count {name}: {per.get(name,0)} != {n}")
    if set(declared) != set(m["split_rule"]["source_manifests"]):
        errors.append("validation_rows_per_source keys != source_manifests "
                      "(explicit zeros required, D5)")
    for name, h in m["split_rule"]["source_manifest_sha256"].items():
        if h is None:
            blockers.append(f"provenance: {name} sha256 null (B6)")
    if m["split_rule"].get("source_repo_commit") is None:
        blockers.append("provenance: source_repo_commit null (B6)")
    if require_frozen:
        if m.get("frozen") is not True:
            errors.append("require-frozen: frozen != true")
        if "_draft" in m:
            errors.append("require-frozen: _draft present")
        for t in tracks:
            for k in ("freeze_blockers",
                      "frames_approx_from_rounded_duration",
                      "duration_s_source_rounded", "licence_url_note"):
                if k in t:
                    errors.append(f"{t['id']}: draft field {k} in frozen")
        if blockers:
            errors.append(f"require-frozen: {len(blockers)} blockers remain")


def _sha256_text(value):
    return isinstance(value, str) and re.fullmatch(r"[0-9a-f]{64}", value) is not None


def _nonempty_text(value):
    return isinstance(value, str) and bool(value.strip())


def _web_url_scheme(url):
    # urlsplit is a parser, not validation. Disallow ambiguous inputs before
    # parsing because Python can silently strip control characters.
    if not isinstance(url, str) or not url or "#" in url or any(
            ch.isspace() or ord(ch) < 32 or ord(ch) == 127 or ch == "\\" for ch in url):
        return None
    try:
        parsed = urlsplit(url)
        port = parsed.port
        if (parsed.scheme not in ("http", "https") or not parsed.hostname
                or parsed.username is not None or parsed.password is not None
                or not parsed.netloc.isascii() or "%" in parsed.netloc
                or parsed.netloc.endswith(":") or port == 0):
            return None
        if parsed.netloc.startswith("["):
            # Require the complete bracketed authority, not a trailing alias.
            if not re.fullmatch(r"\[[^\]]+\](?::[0-9]+)?", parsed.netloc):
                return None
            ipaddress.IPv6Address(parsed.hostname)
        else:
            host = parsed.hostname.removesuffix(".")
            if not host or len(host) > 253 or not all(
                    re.fullmatch(r"[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?", label)
                    for label in host.split(".")):
                return None
            if len(host.split(".")) == 4 and all(label.isdecimal() for label in host.split(".")):
                ipaddress.IPv4Address(host)
    except ValueError:
        return None
    return parsed.scheme


def _argv_vector(value):
    return (isinstance(value, list) and bool(value) and _nonempty_text(value[0])
            and all(isinstance(arg, str) and "\x00" not in arg for arg in value))


def validate_pins(p, require_frozen, errors, blockers):
    pins = p.get("pins", {})
    manual = set(p.get("manual_only_not_in_pins", {}))
    for rid in sorted(manual & set(pins)):
        errors.append(f"pins: manual-only {rid} present in pins (D3)")
    for rid in ("sac-veryhigh", "sac-best", "alac", "tta"):
        if rid not in pins:
            errors.append(f"pins: registry row {rid} missing (G5)")
    for rid, row in sorted(pins.items()):
        if not isinstance(row, dict):
            errors.append(f"pins {rid}: row must be an object")
            continue
        for k in ("encode_argv", "decode_argv", "version_argv",
                  "thread_control", "container_accounting",
                  "timeout_policy", "track_scope", "status"):
            if k not in row:
                errors.append(f"pins {rid}: missing settings field {k} (D3)")
        if row.get("track_scope") not in ("all87", "archival28"):
            errors.append(f"pins {rid}: bad track_scope")
        url = row.get("url")
        if url is not None:
            scheme = _web_url_scheme(url)
            if scheme is None:
                errors.append(f"pins {rid}: malformed or unsupported resource URL (G6)")
            elif scheme == "http":
                exc = row.get("http_exception")
                if not (isinstance(exc, dict) and _nonempty_text(exc.get("decision"))
                        and _nonempty_text(exc.get("date")) and _sha256_text(row.get("sha256"))):
                    errors.append(f"pins {rid}: http url without recorded "
                                  "http_exception decision+date+sha256 (G6)")
        for k in ("sha256", "licence_text_sha256", "binary_sha256"):
            if row.get(k) is not None and not _sha256_text(row[k]):
                errors.append(f"pins {rid}: malformed {k}")
        for k in ("version", "version_output"):
            if row.get(k) is not None and not _nonempty_text(row[k]):
                errors.append(f"pins {rid}: empty or malformed {k}")
        if row.get("status") == "unresolved_blocker":
            blockers.append(f"pins {rid}: unresolved_blocker (G5)")
            if require_frozen:
                errors.append(f"pins {rid}: unresolved at freeze")
        for k in ("url", "sha256", "licence_text_sha256",
                  "binary_sha256", "version_output", "version"):
            if row.get(k) is None:
                blockers.append(f"pins {rid}: {k} null")
        if require_frozen:
            if row.get("argv_verified") is not True:
                errors.append(f"pins {rid}: argv not verified at freeze")
            for k in ("encode_argv", "decode_argv", "version_argv"):
                if not _argv_vector(row.get(k)):
                    errors.append(f"pins {rid}: missing or malformed {k} at freeze")
    if require_frozen and blockers:
        errors.append("require-frozen: pin blockers remain (see list)")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--manifest", default=str(
        BENCH / "corpus-public.validation87.draft.json"))
    ap.add_argument("--schema", default=str(
        BENCH / "corpus-public.schema.draft.json"))
    ap.add_argument("--pins", default=str(
        BENCH / "competitor-pins.draft.json"))
    ap.add_argument("--require-frozen", action="store_true")
    a = ap.parse_args()
    m = json.loads(Path(a.manifest).read_text())
    p = json.loads(Path(a.pins).read_text())
    errors, blockers = [], []
    try:
        import jsonschema
        schema = json.loads(Path(a.schema).read_text())
        v = jsonschema.Draft202012Validator(schema)
        v.check_schema(schema)
        for e in sorted(v.iter_errors(m), key=lambda e: list(e.path)):
            errors.append(f"schema: {'/'.join(map(str, e.path))}: {e.message}")
    except ImportError:
        errors.append("jsonschema unavailable; schema not checked "
                      "(fail closed: install jsonschema)")
    validate_manifest(m, a.require_frozen, errors, blockers)
    validate_pins(p, a.require_frozen, errors, blockers)
    print(json.dumps({"valid_draft": not errors,
                      "require_frozen": a.require_frozen,
                      "errors": errors,
                      "blocker_count": len(blockers),
                      "blockers_sample": blockers[:12]}, indent=1))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
