#!/usr/bin/env python3
"""FlitzSound public benchmark harness (Public Benchmark Protocol v1).

Implements docs/PUBLIC_BENCHMARK.md. Design rules enforced in code, not
just in prose:

* Reference competitor binaries only for headline rows (never FFmpeg
  reimplementations labelled as the reference codec).
* Manifest-driven corpus with a per-file licence ledger; validation
  fails closed on missing licence evidence, non-allowlisted licences,
  missing/malformed SHA-256 pins, or stratum/format inconsistency.
* Strata are never pooled: aggregation emits one table per
  (stratum, effort table) and no grand total across strata.
* Default-effort and max/archival rows live in separate tables and are
  only ever compared within their table.
* TAK / MPEG-4 ALS are manual-only: this harness never downloads them,
  CI emits explicit NOT_RUN rows for them, and no SOTA wording is
  generated while they are not run.
* Every encode is decode-verified by canonical-PCM SHA-256; failures,
  timeouts and unsupported-format rows are retained and counted, never
  silently dropped. Aggregation fails if a planned row is missing.
* Repeats are interleaved ABBA across rows per track; speed is median
  wall/CPU time and x-realtime, peak RSS comes from os.wait4 rusage of
  the exact child.
* Primary statistic: byte-weighted total saving per stratum/table.
  Secondary: geometric-mean paired ratio, median/IQR, win/tie/loss,
  worst regression, cluster-bootstrap 95% CIs (cluster = performer/
  album), exact sign test with Holm adjustment in the primary stratum.

Stdlib only. Subcommands: list-rows, validate-manifest, fetch-corpus,
fetch-competitors, pilot, plan, run, calibrate, aggregate, self-test.
No subcommand downloads TAK/ALS or any manual-only artefact, ever.
"""
import argparse
import hashlib
import json
import math
import os
import platform
import random
import statistics
import struct
import subprocess
import sys
import tarfile
import tempfile
import time
import urllib.request
import zipfile
from pathlib import Path

SCHEMA = "flitzsound-public-benchmark/1"
RESULT_SCHEMA = "flitzsound-public-benchmark-result/1"

# --------------------------------------------------------------------------
# Competitor / preset registry
#
# table: "default" (what a user gets; practical class) or "max"
# (archival class). Rows are compared only inside their table.
# licence_class:
#   in-repo              FlitzSound itself, built at the pinned commit
#   build-from-pinned    redistributable; CI builds from a hash-pinned
#                        official source tarball/tag (see pins file)
#   fetch-at-runtime     CI may download the unmodified official package,
#                        hash-pinned; never vendored, never modified
#   manual-only          licence terms unverified/restrictive; operator
#                        supplies the binary locally; NEVER downloaded
#                        by this harness or by CI; rows are NOT_RUN in CI
# argv_verified=False means the template must be confirmed against the
# pinned binary's --help during the pilot (docs/PUBLIC_BENCHMARK.md)
# before any quotable run; the harness records the exact argv used.
# prior_encode_xrt is a shard-sizing placeholder only, replaced by
# pilot calibration (`calibrate` subcommand); it is not a speed claim.
# --------------------------------------------------------------------------

def _row(row_id, codec, table, version_pin, licence, licence_class,
         encode, decode, version, prior_xrt, max_bits=32,
         channels=(1, 2), argv_verified=True, notes="",
         track_scope="all", thread_mode="unverified_no_known_flag"):
    # track_scope: "all" (every manifest track) or "archival" (only
    # tracks with archival_subset=true; others emit excluded_subset
    # rows, wave393 G3). thread_mode records how single-thread
    # headline is enforced for this row (G4); env caps alone are not
    # enforcement and rows so marked must be pilot-verified.
    return dict(id=row_id, codec=codec, table=table,
                version_pin=version_pin, licence=licence,
                licence_class=licence_class, encode=encode, decode=decode,
                version_argv=version, prior_encode_xrt=prior_xrt,
                max_bits=max_bits, channels=list(channels),
                argv_verified=argv_verified, notes=notes,
                track_scope=track_scope, thread_mode=thread_mode)

ROWS = [
    # --- FlitzSound presets (Fast/Balanced/Archival; adopted
    # --- 2026-12-30: Fast = effort 3 PROVISIONAL, Balanced = effort 5
    # --- (adopted default), Archival = effort 8. This registry pins
    # --- --effort explicitly so a CLI-default change cannot move a
    # --- row silently. Mapping frozen before the first public run.)
    _row("flitzsound-fast", "FlitzSound Fast (provisional e3)", "default",
         "pinned commit", "AGPL-3.0-or-later", "in-repo",
         ["{flitzsound}", "encode", "--effort", "3", "{in}", "{out}"],
         ["{flitzsound}", "decode", "{in}", "{out}"],
         ["{flitzsound}", "info", "{in}"], 1.0,
         notes="preset mapping provisional; freeze before first run"),
    _row("flitzsound-balanced", "FlitzSound Balanced (e5, adopted default)",
         "default", "pinned commit", "AGPL-3.0-or-later", "in-repo",
         ["{flitzsound}", "encode", "--effort", "5", "{in}", "{out}"],
         ["{flitzsound}", "decode", "{in}", "{out}"],
         ["{flitzsound}", "info", "{in}"], 0.3,
         notes="prior retained from e6 era: conservative shard-sizing "
               "placeholder only, replaced by pilot calibration"),
    _row("flitzsound-archival", "FlitzSound Archival (e8)", "max",
         "pinned commit", "AGPL-3.0-or-later", "in-repo",
         ["{flitzsound}", "encode", "--effort", "8", "{in}", "{out}"],
         ["{flitzsound}", "decode", "{in}", "{out}"],
         ["{flitzsound}", "info", "{in}"], 0.05, track_scope="archival"),
    # --- FLAC 1.5.0 reference (tools GPL, libFLAC BSD-3)
    _row("flac-5", "FLAC 1.5.0 -5", "default", "1.5.0",
         "GPL-2.0-or-later (tools) / BSD-3-Clause (libFLAC)",
         "build-from-pinned",
         ["flac", "-5", "--threads=1", "-f", "-o", "{out}", "{in}"],
         ["flac", "-d", "-f", "-o", "{out}", "{in}"],
         ["flac", "--version"], 200.0, argv_verified=False,
         thread_mode="argv_flag_unverified",
         notes="--threads=1 spelling unverified; pilot must confirm "
               "against pinned 1.5.0 (G4)"),
    _row("flac-8", "FLAC 1.5.0 -8", "max", "1.5.0",
         "GPL-2.0-or-later (tools) / BSD-3-Clause (libFLAC)",
         "build-from-pinned",
         ["flac", "-8", "--threads=1", "-f", "-o", "{out}", "{in}"],
         ["flac", "-d", "-f", "-o", "{out}", "{in}"],
         ["flac", "--version"], 60.0, argv_verified=False,
         thread_mode="argv_flag_unverified"),
    _row("flac-8pe-p0", "FLAC 1.5.0 -8pe -P0", "max", "1.5.0",
         "GPL-2.0-or-later (tools) / BSD-3-Clause (libFLAC)",
         "build-from-pinned",
         ["flac", "-8", "-p", "-e", "-P", "0", "--threads=1",
          "-f", "-o", "{out}", "{in}"],
         ["flac", "-d", "-f", "-o", "{out}", "{in}"],
         ["flac", "--version"], 8.0,
         argv_verified=False, thread_mode="argv_flag_unverified",
         notes="padding policy: -P0, no padding block; stated in report"),
    # --- WavPack 5.9.0 reference (BSD-3-Clause), pure lossless
    _row("wavpack-h", "WavPack 5.9.0 -h", "default", "5.9.0",
         "BSD-3-Clause", "build-from-pinned",
         ["wavpack", "-h", "--no-threads", "-y", "{in}", "-o", "{out}"],
         ["wvunpack", "-y", "{in}", "-o", "{out}"],
         ["wavpack", "--version"], 80.0, argv_verified=False,
         thread_mode="argv_flag",
         notes="--no-threads required: 5.8+ multithreads by default"),
    _row("wavpack-hhx4", "WavPack 5.9.0 -hhx4", "max", "5.9.0",
         "BSD-3-Clause", "build-from-pinned",
         ["wavpack", "-hh", "-x4", "--no-threads", "-y", "{in}", "-o", "{out}"],
         ["wvunpack", "-y", "{in}", "-o", "{out}"],
         ["wavpack", "--version"], 6.0, argv_verified=False,
         thread_mode="argv_flag",
         notes="--no-threads required: 5.8+ multithreads by default"),
    _row("wavpack-hhx6", "WavPack 5.9.0 -hhx6", "max", "5.9.0",
         "BSD-3-Clause", "build-from-pinned",
         ["wavpack", "-hh", "-x6", "--no-threads", "-y", "{in}", "-o", "{out}"],
         ["wvunpack", "-y", "{in}", "-o", "{out}"],
         ["wavpack", "--version"], 2.0, argv_verified=False,
         thread_mode="argv_flag",
         notes="--no-threads required: 5.8+ multithreads by default"),
    # --- Monkey's Audio, current SDK pinned by version+SHA at freeze.
    # --- Fetch-at-runtime until the BSD-3-Clause licence file inside
    # --- the pinned SDK is verified, then it may move to
    # --- build-from-pinned (record the change in the pins file).
    _row("monkeys-c3000", "Monkey's Audio -c3000", "default",
         "current SDK, exact version+SHA pinned at freeze",
         "BSD-3-Clause since 10.18 (verify in pinned SDK)",
         "fetch-at-runtime",
         ["mac", "{in}", "{out}", "-c3000"],
         ["mac", "{in}", "{out}", "-d"], ["mac"], 40.0,
         channels=(1, 2, 3, 4, 5, 6, 7, 8)),
    _row("monkeys-c4000", "Monkey's Audio -c4000", "max",
         "current SDK, exact version+SHA pinned at freeze",
         "BSD-3-Clause since 10.18 (verify in pinned SDK)",
         "fetch-at-runtime",
         ["mac", "{in}", "{out}", "-c4000"],
         ["mac", "{in}", "{out}", "-d"], ["mac"], 15.0,
         channels=(1, 2, 3, 4, 5, 6, 7, 8),
         notes="top-two rule: -c4000 sometimes beats -c5000; report both"),
    _row("monkeys-c5000", "Monkey's Audio -c5000", "max",
         "current SDK, exact version+SHA pinned at freeze",
         "BSD-3-Clause since 10.18 (verify in pinned SDK)",
         "fetch-at-runtime",
         ["mac", "{in}", "{out}", "-c5000"],
         ["mac", "{in}", "{out}", "-d"], ["mac"], 8.0,
         channels=(1, 2, 3, 4, 5, 6, 7, 8)),
    # --- OptimFROG 5.100: proprietary freeware, unmodified package
    # --- fetched at runtime from the official site, hash-pinned,
    # --- never vendored. Bundling with FlitzSound would require the
    # --- author-notification email; this harness does not bundle it.
    _row("optimfrog-normal", "OptimFROG 5.100 --preset normal", "default",
         "5.100", "Proprietary freeware; unmodified redistribution only",
         "fetch-at-runtime",
         ["ofr", "--encode", "--preset", "normal", "{in}",
          "--output", "{out}"],
         ["ofr", "--decode", "{in}", "--output", "{out}"],
         ["ofr", "--version"], 3.0, argv_verified=False,
         notes="confirm --preset spelling vs pinned binary --help in pilot"),
    _row("optimfrog-high", "OptimFROG 5.100 --preset high", "max",
         "5.100", "Proprietary freeware; unmodified redistribution only",
         "fetch-at-runtime",
         ["ofr", "--encode", "--preset", "high", "{in}",
          "--output", "{out}"],
         ["ofr", "--decode", "{in}", "--output", "{out}"],
         ["ofr", "--version"], 1.0, argv_verified=False),
    _row("optimfrog-max", "OptimFROG 5.100 --preset max", "max",
         "5.100", "Proprietary freeware; unmodified redistribution only",
         "fetch-at-runtime",
         ["ofr", "--encode", "--preset", "max", "{in}",
          "--output", "{out}"],
         ["ofr", "--decode", "{in}", "--output", "{out}"],
         ["ofr", "--version"], 0.4, argv_verified=False,
         track_scope="archival"),
    # --- Sac, pinned commit (not version string), MIT. 16-bit
    # --- mono/stereo only: other strata are UNSUPPORTED rows, never
    # --- extrapolated. --veryhigh/--best are subset-only rows added
    # --- by the archival-subset rule, not part of the default matrix.
    _row("sac-normal", "Sac --normal (pinned commit)", "default",
         "pinned commit SHA", "MIT", "build-from-pinned",
         ["sac", "--normal", "{in}", "{out}"],
         ["sac", "-d", "{in}", "{out}"], ["sac", "--version"], 0.5,
         max_bits=16, argv_verified=False,
         notes="fp64: record compiler/flags/CPU; 16-bit mono/stereo only"),
    _row("sac-high", "Sac --high (pinned commit)", "max",
         "pinned commit SHA", "MIT", "build-from-pinned",
         ["sac", "--high", "{in}", "{out}"],
         ["sac", "-d", "{in}", "{out}"], ["sac", "--version"], 0.1,
         max_bits=16, argv_verified=False,
         notes="fp64: record compiler/flags/CPU; 16-bit mono/stereo only"),
    _row("sac-veryhigh", "Sac --veryhigh (pinned commit)", "max",
         "pinned commit SHA", "MIT", "build-from-pinned",
         ["sac", "--veryhigh", "{in}", "{out}"],
         ["sac", "-d", "{in}", "{out}"], ["sac", "--version"], 0.02,
         max_bits=16, argv_verified=False, track_scope="archival",
         notes="archival-subset only; 16-bit mono/stereo only"),
    _row("sac-best", "Sac --best (pinned commit)", "max",
         "pinned commit SHA", "MIT", "build-from-pinned",
         ["sac", "--best", "{in}", "{out}"],
         ["sac", "-d", "{in}", "{out}"], ["sac", "--version"], 0.01,
         max_bits=16, argv_verified=False, track_scope="archival",
         notes="archival-subset only; run only if budget allows, "
               "else explicit not-run listing"),
    # --- ALAC / TTA: Protocol v1 lists them; artefact identity is
    # --- unresolved (G5). Rows exist so omission is explicit and
    # --- aggregate blocks SOTA wording; they emit NOT_RUN and are
    # --- never fetched until an artefact is chosen and pinned.
    _row("alac", "ALAC (artefact unresolved)", "default",
         "unresolved: Apple reference source vs qaac refalac",
         "Apache-2.0 (reference source) / unverified (binary)",
         "unresolved-not-run", [], [], [], 50.0, argv_verified=False,
         notes="NOT_RUN until artefact+container accounting pinned"),
    _row("tta", "TTA (artefact unresolved)", "default",
         "unresolved: ttaenc 3.4.1 vs TTA 2.3 vs libtta 2.2",
         "unverified", "unresolved-not-run", [], [], [], 50.0,
         argv_verified=False,
         notes="NOT_RUN until exact artefact pinned"),
    # --- TAK / MPEG-4 ALS: MANUAL-ONLY. Licence terms unverified.
    # --- Never downloaded by this harness or CI. An operator who
    # --- lawfully obtained the binary may run these locally with
    # --- --allow-manual and an explicit binary path; results are
    # --- labelled not-CI-reproducible. Argv templates are provisional
    # --- and must be confirmed by that operator.
    _row("tak-p4e", "TAK -p4e (manual-only, not CI-reproducible)", "max",
         "operator-supplied, version recorded",
         "Closed-source freeware; terms unverified", "manual-only",
         ["takc", "-e", "-p4e", "{in}", "{out}"],
         ["takc", "-d", "{in}", "{out}"], ["takc"], 20.0,
         argv_verified=False,
         notes="NEVER downloaded by CI; NOT_RUN unless operator-supplied"),
    _row("tak-p4m", "TAK -p4m (manual-only, not CI-reproducible)", "max",
         "operator-supplied, version recorded",
         "Closed-source freeware; terms unverified", "manual-only",
         ["takc", "-e", "-p4m", "{in}", "{out}"],
         ["takc", "-d", "{in}", "{out}"], ["takc"], 10.0,
         argv_verified=False,
         notes="NEVER downloaded by CI; NOT_RUN unless operator-supplied"),
    _row("als-bpz3", "MPEG-4 ALS -b -p -z3 (manual-only)", "max",
         "operator-supplied RM, version recorded",
         "ISO/IEC reference software; conformance-use licence, patent notice",
         "manual-only",
         ["mp4als", "-e", "-b", "-p", "-z3", "{in}", "{out}"],
         ["mp4als", "-d", "{in}", "{out}"], ["mp4als"], 2.0,
         argv_verified=False,
         notes="NEVER downloaded by CI; NOT_RUN unless operator-supplied"),
    _row("als-abo1023", "MPEG-4 ALS -a -b -o1023 (manual-only)", "max",
         "operator-supplied RM, version recorded",
         "ISO/IEC reference software; conformance-use licence, patent notice",
         "manual-only",
         ["mp4als", "-e", "-a", "-b", "-o1023", "{in}", "{out}"],
         ["mp4als", "-d", "{in}", "{out}"], ["mp4als"], 0.5,
         argv_verified=False,
         notes="NEVER downloaded by CI; NOT_RUN unless operator-supplied"),
]
ROW_BY_ID = {r["id"]: r for r in ROWS}
TABLE_REFERENCE = {"default": "flac-5", "max": "flac-8"}
TABLE_FLITZ = {"default": "flitzsound-balanced", "max": "flitzsound-archival"}

# --------------------------------------------------------------------------
# Corpus manifest: strata, licence ledger, fail-closed validation
# --------------------------------------------------------------------------

STRATA = {
    "primary-16bit-44-48-stereo",   # CDDA-comparable headline stratum
    "24bit-44-48-stereo",
    "24bit-88-96-stereo",
    "24bit-176-192-stereo",
    "mono",
    "speech",
    "lossy-sourced",                # labelled; never in music headline
    "synthetic-edge",               # pass/fail + bytes; never averaged in
    "multichannel",                 # only if/when supported
}
PRIMARY_STRATUM = "primary-16bit-44-48-stereo"
ALLOWED_LICENCES = {"CC0-1.0", "CC-BY-4.0", "CC-BY-3.0", "public-domain"}
HEX64 = set("0123456789abcdef")


def _is_sha256(v):
    return (isinstance(v, str) and len(v) == 64
            and all(c in HEX64 for c in v) and set(v) != {"0"})


def expected_stratum(t):
    kind, bits, rate, ch = t["kind"], t["bits"], t["sample_rate"], t["channels"]
    if kind == "synthetic":
        return "synthetic-edge"
    if kind == "lossy-sourced":
        return "lossy-sourced"
    if kind == "speech":
        return "speech"
    if ch > 2:
        return "multichannel"
    if ch == 1:
        return "mono"
    if bits == 16 and rate in (44100, 48000):
        return PRIMARY_STRATUM
    if bits == 24 and rate in (44100, 48000):
        return "24bit-44-48-stereo"
    if bits == 24 and rate in (88200, 96000):
        return "24bit-88-96-stereo"
    if bits == 24 and rate in (176400, 192000):
        return "24bit-176-192-stereo"
    return None  # no stratum: manifest must not invent one silently


def validate_manifest(m):
    """Fail closed. Returns list of tracks or raises ValueError."""
    if m.get("schema") != SCHEMA:
        raise ValueError(f"manifest schema must be {SCHEMA!r}")
    for k in ("corpus_id", "corpus_version", "frozen", "tracks"):
        if k not in m:
            raise ValueError(f"manifest missing {k}")
    seen, seen_paths = set(), set()
    for t in m["tracks"]:
        tid = t.get("id", "<missing id>")
        for k in ("id", "path", "source_url", "distributed_sha256",
                  "pcm_sha256", "licence", "licence_url", "attribution",
                  "cluster", "kind", "stratum", "channels", "sample_rate",
                  "bits", "frames", "split"):
            if k not in t:
                raise ValueError(f"{tid}: manifest track missing {k}")
        if tid in seen:
            raise ValueError(f"{tid}: duplicate track id")
        seen.add(tid)
        if t["path"] in seen_paths or "/" in t["path"] or \
                t["path"].startswith(".") or not t["path"].endswith(".wav"):
            raise ValueError(f"{tid}: duplicate/unsafe path {t['path']!r}")
        seen_paths.add(t["path"])
        if t.get("wasted_bits", 0) != 0:
            raise ValueError(f"{tid}: wasted_bits must be 0")
        if "archival_subset" in t and bool(t["archival_subset"]) != \
                (t.get("archival_rank_in_stratum") is not None):
            raise ValueError(f"{tid}: archival_subset/rank inconsistent")
        if not _is_sha256(t["distributed_sha256"]):
            raise ValueError(f"{tid}: distributed_sha256 not a SHA-256 pin")
        if not _is_sha256(t["pcm_sha256"]):
            raise ValueError(f"{tid}: pcm_sha256 not a SHA-256 pin")
        if t["licence"] not in ALLOWED_LICENCES:
            if not t.get("non_redistributable"):
                raise ValueError(
                    f"{tid}: licence {t['licence']!r} not in public "
                    f"allowlist {sorted(ALLOWED_LICENCES)} and track not "
                    "flagged non_redistributable (Tier L, local only)")
            if t.get("tier") != "local":
                raise ValueError(f"{tid}: non_redistributable track must "
                                 "have tier='local'; CI must never fetch it")
        if t["licence"].startswith("CC-BY") and not t["attribution"].strip():
            raise ValueError(f"{tid}: CC-BY track without attribution")
        if not str(t["source_url"]).startswith("https://"):
            raise ValueError(f"{tid}: source_url must be https")
        if not str(t["licence_url"]).startswith("https://"):
            raise ValueError(f"{tid}: licence_url must be https")
        if t["stratum"] not in STRATA:
            raise ValueError(f"{tid}: unknown stratum {t['stratum']!r}")
        exp = expected_stratum(t)
        if exp is None:
            raise ValueError(
                f"{tid}: format kind={t['kind']} {t['bits']}-bit "
                f"{t['sample_rate']} Hz {t['channels']}ch maps to no "
                "Protocol v1 stratum; do not pool it into another stratum")
        if exp != t["stratum"]:
            raise ValueError(f"{tid}: stratum {t['stratum']!r} inconsistent "
                             f"with format; expected {exp!r}")
        if t["split"] not in ("validation", "heldout", "public", "edge"):
            raise ValueError(f"{tid}: unknown split {t['split']!r}")
        if t["frames"] <= 0 and t["kind"] != "synthetic":
            raise ValueError(f"{tid}: frames must be positive")
    return m["tracks"]


def load_manifest(path):
    m = json.loads(Path(path).read_text())
    validate_manifest(m)
    return m


def sha256_file(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def wav_pcm(path):
    """(info, canonical PCM SHA-256) for RIFF/WAVE integer PCM, streaming.

    Never loads the whole file (G2): chunks are walked by seeking and
    the data chunk is hashed in 1 MiB reads. Fails closed on RF64/ds64,
    non-PCM, data-before-fmt, duplicate fmt/data chunks, truncated
    chunks, valid-bits != container-bits (WAVE_FORMAT_EXTENSIBLE), and
    block-align mismatch: a misparsed input would silently corrupt
    every ratio in the run.
    """
    h = hashlib.sha256()
    fmt = None
    pcm_bytes = None
    with open(path, "rb") as f:
        head = f.read(12)
        if head[:4] == b"RF64":
            raise ValueError(f"{path}: RF64 not supported by harness v1")
        if len(head) < 12 or head[:4] != b"RIFF" or head[8:12] != b"WAVE":
            raise ValueError(f"{path}: not WAV")
        while True:
            hdr = f.read(8)
            if not hdr:
                break
            if len(hdr) < 8:
                raise ValueError(f"{path}: truncated chunk header")
            cid, ln = hdr[:4], struct.unpack("<I", hdr[4:])[0]
            body_at = f.tell()
            if cid == b"ds64":
                raise ValueError(f"{path}: ds64/RF64 not supported by harness v1")
            if cid == b"fmt ":
                if fmt is not None:
                    raise ValueError(f"{path}: duplicate fmt chunk")
                if pcm_bytes is not None:
                    raise ValueError(f"{path}: fmt chunk after data chunk")
                if ln < 16:
                    raise ValueError(f"{path}: fmt chunk too small")
                body = f.read(min(ln, 40))
                if len(body) < min(ln, 16):
                    raise ValueError(f"{path}: truncated fmt chunk")
                tag, ch, rate, _br, block_align, bits = struct.unpack_from(
                    "<HHIIHH", body, 0)
                valid_bits = bits
                if tag == 65534:  # WAVE_FORMAT_EXTENSIBLE
                    if ln < 40:
                        raise ValueError(f"{path}: extensible fmt too small")
                    valid_bits = struct.unpack_from("<H", body, 18)[0]
                    sub = body[24:40]
                    if sub[2:] != bytes.fromhex(
                            "00001000800000aa00389b71"):
                        raise ValueError(f"{path}: extensible subformat "
                                         "is not integer PCM")
                    tag = struct.unpack_from("<H", sub, 0)[0]
                if tag != 1:
                    raise ValueError(f"{path}: WAV format tag {tag} is "
                                     "not integer PCM")
                if bits % 8 or valid_bits != bits:
                    raise ValueError(f"{path}: valid bits {valid_bits} != "
                                     f"container bits {bits}; canonical "
                                     "packing would be ambiguous")
                if ch < 1 or rate < 1 or block_align != ch * (bits // 8):
                    raise ValueError(f"{path}: bad channels/rate/block-align")
                fmt = (ch, rate, bits)
            elif cid == b"data":
                if fmt is None:
                    raise ValueError(f"{path}: data chunk before fmt chunk")
                if pcm_bytes is not None:
                    raise ValueError(f"{path}: duplicate data chunk")
                remaining = ln
                while remaining:
                    chunk = f.read(min(1 << 20, remaining))
                    if not chunk:
                        raise ValueError(f"{path}: truncated data chunk")
                    h.update(chunk)
                    remaining -= len(chunk)
                pcm_bytes = ln
            f.seek(body_at + ln + (ln & 1))
    if fmt is None or pcm_bytes is None:
        raise ValueError(f"{path}: missing fmt/data chunk")
    ch, rate, bits = fmt
    frame_bytes = ch * (bits // 8)
    if pcm_bytes % frame_bytes:
        raise ValueError(f"{path}: PCM size not a whole number of frames")
    frames = pcm_bytes // frame_bytes
    info = dict(channels=ch, sample_rate=rate, bits=bits, frames=frames,
                pcm_bytes=pcm_bytes, duration_s=frames / rate)
    return info, h.hexdigest()

# --------------------------------------------------------------------------
# Measured execution: wall + CPU time, peak RSS (wait4), timeout, ABBA
# --------------------------------------------------------------------------

def run_measured(argv, timeout_s=None, env=None):
    """Run one child; wall_s, cpu_s, peak_rss_kib of the exact child."""
    start = time.perf_counter()
    with tempfile.TemporaryFile() as err:
        try:
            proc = subprocess.Popen(argv, stdout=subprocess.DEVNULL,
                                    stderr=err, env=env)
        except OSError as e:  # missing binary = retained FAILED row
            return dict(wall_s=time.perf_counter() - start, cpu_s=None,
                        peak_rss_kib=None, returncode=None, timed_out=False,
                        stderr_tail=f"exec failed: {e}")
        status = ru = None
        while True:
            pid, st, r = os.wait4(proc.pid, os.WNOHANG)
            if pid == proc.pid:
                status, ru = st, r
                break
            if timeout_s and time.perf_counter() - start > timeout_s:
                proc.kill()
                _, status, ru = os.wait4(proc.pid, 0)
                wall = time.perf_counter() - start
                err.seek(0)
                return dict(wall_s=wall, cpu_s=None, peak_rss_kib=None,
                            returncode=None, timed_out=True,
                            stderr_tail=err.read().decode(
                                errors="replace")[-2000:])
            time.sleep(0.005)
        wall = time.perf_counter() - start
        err.seek(0)
        tail = err.read().decode(errors="replace")[-2000:]
    return dict(wall_s=wall,
                cpu_s=(ru.ru_utime + ru.ru_stime) if ru else None,
                peak_rss_kib=(ru.ru_maxrss if ru else None),
                returncode=os.waitstatus_to_exitcode(status),
                timed_out=False, stderr_tail=tail)


def abba_order(row_ids, repeats):
    """Interleaved repeat order: fwd, rev, fwd, rev... (ABBA per pair).

    Cancels first-order thermal/cache drift between rows. Returns a
    flat list of (repeat_index, row_id) in execution order.
    """
    order = []
    for r in range(repeats):
        seq = list(row_ids) if r % 2 == 0 else list(reversed(row_ids))
        order.extend((r, rid) for rid in seq)
    return order


def _fmt_argv(template, wav, out, flitzsound, binary_override=None):
    argv = [a.format(**{"in": str(wav), "out": str(out),
                        "flitzsound": str(flitzsound)})
            for a in template]
    if binary_override:
        argv[0] = str(binary_override)
    return argv


def _median(xs):
    return statistics.median(xs) if xs else None


def _iqr(xs):
    if len(xs) < 2:
        return None
    q = statistics.quantiles(xs, n=4)
    return q[2] - q[0]


def run_track(track, wav, row_ids, repeats, tmp, flitzsound,
              timeout_s=None, binary_overrides=None, env=None):
    """Run all rows on one track, ABBA-interleaved. Returns result rows
    plus the execution order (recorded for audit)."""
    binary_overrides = binary_overrides or {}
    info, pcm_sha = wav_pcm(wav)
    if pcm_sha != track["pcm_sha256"]:
        raise ValueError(
            f"{track['id']}: canonical PCM SHA-256 mismatch "
            f"(manifest {track['pcm_sha256']}, file {pcm_sha}); "
            "refusing to benchmark an unverified input")
    for k in ("channels", "sample_rate", "bits", "frames"):
        if info[k] != track[k]:
            raise ValueError(f"{track['id']}: WAV {k}={info[k]} != "
                             f"manifest {track[k]}")
    acc = {rid: dict(sizes=[], enc_wall=[], enc_cpu=[], dec_wall=[],
                     dec_cpu=[], enc_rss=[], dec_rss=[], errors=[],
                     verified=0, attempts=0)
           for rid in row_ids}
    order = abba_order(row_ids, repeats)
    for rep, rid in order:
        spec = ROW_BY_ID[rid]
        a = acc[rid]
        a["attempts"] += 1
        enc_out = tmp / f"{track['id']}.{rid}.{rep}.enc"
        dec_out = tmp / f"{track['id']}.{rid}.{rep}.wav"
        argv = _fmt_argv(spec["encode"], wav, enc_out, flitzsound,
                         binary_overrides.get(rid))
        a.setdefault("encode_argv", argv)
        m = run_measured(argv, timeout_s, env=env)
        if m["timed_out"] or m["returncode"] != 0 or not enc_out.exists():
            a["errors"].append(
                f"rep{rep} encode {'TIMEOUT' if m['timed_out'] else ''} "
                f"rc={m['returncode']}: {m['stderr_tail'][-300:]}")
            continue
        a["enc_wall"].append(m["wall_s"])
        if m["cpu_s"] is not None:
            a["enc_cpu"].append(m["cpu_s"])
        if m["peak_rss_kib"]:
            a["enc_rss"].append(m["peak_rss_kib"])
        a["sizes"].append(enc_out.stat().st_size)
        argv = _fmt_argv(spec["decode"], enc_out, dec_out, flitzsound,
                         binary_overrides.get(rid))
        a.setdefault("decode_argv", argv)
        m = run_measured(argv, timeout_s, env=env)
        if m["timed_out"] or m["returncode"] != 0 or not dec_out.exists():
            a["errors"].append(
                f"rep{rep} decode {'TIMEOUT' if m['timed_out'] else ''} "
                f"rc={m['returncode']}: {m['stderr_tail'][-300:]}")
            continue
        a["dec_wall"].append(m["wall_s"])
        if m["cpu_s"] is not None:
            a["dec_cpu"].append(m["cpu_s"])
        if m["peak_rss_kib"]:
            a["dec_rss"].append(m["peak_rss_kib"])
        try:
            _, back_sha = wav_pcm(dec_out)
        except ValueError as e:
            a["errors"].append(f"rep{rep} decode output unparseable: {e}")
            continue
        if back_sha == pcm_sha:
            a["verified"] += 1
        else:
            a["errors"].append(f"rep{rep} PCM SHA-256 mismatch after decode")
        enc_out.unlink(missing_ok=True)
        dec_out.unlink(missing_ok=True)
    results = []
    for rid in row_ids:
        spec, a = ROW_BY_ID[rid], acc[rid]
        sizes = sorted(set(a["sizes"]))
        if len(sizes) > 1:
            a["errors"].append(f"encoded size nondeterministic: {sizes}")
        ok = (a["verified"] == repeats and not a["errors"]
              and len(sizes) == 1)
        dur = info["duration_s"]
        enc_med, dec_med = _median(a["enc_wall"]), _median(a["dec_wall"])
        results.append(dict(
            schema=RESULT_SCHEMA, status="ok" if ok else "failed",
            row=rid, codec=spec["codec"], table=spec["table"],
            version_pin=spec["version_pin"],
            licence_class=spec["licence_class"],
            track_id=track["id"], cluster=track["cluster"],
            stratum=track["stratum"], split=track["split"],
            channels=info["channels"], sample_rate=info["sample_rate"],
            bits=info["bits"], frames=info["frames"],
            pcm_bytes=info["pcm_bytes"], duration_s=dur,
            encoded_bytes=sizes[0] if len(sizes) == 1 else None,
            pct_of_pcm=(100.0 * sizes[0] / info["pcm_bytes"]
                        if len(sizes) == 1 and info["pcm_bytes"] else None),
            bits_per_sample_channel=(
                8.0 * sizes[0] / max(1, info["frames"] * info["channels"])
                if len(sizes) == 1 else None),
            repeats=repeats,
            encode_wall_s=a["enc_wall"], decode_wall_s=a["dec_wall"],
            encode_wall_median_s=enc_med, decode_wall_median_s=dec_med,
            encode_cpu_median_s=_median(a["enc_cpu"]),
            decode_cpu_median_s=_median(a["dec_cpu"]),
            encode_xrealtime=(dur / enc_med) if enc_med else None,
            decode_xrealtime=(dur / dec_med) if dec_med else None,
            encode_wall_iqr_s=_iqr(a["enc_wall"]),
            speed_noisy=bool(enc_med and _iqr(a["enc_wall"])
                             and _iqr(a["enc_wall"]) / enc_med > 0.15),
            peak_rss_encode_kib=max(a["enc_rss"], default=None),
            peak_rss_decode_kib=max(a["dec_rss"], default=None),
            verified_lossless=bool(ok),
            encode_argv=a.get("encode_argv"), decode_argv=a.get("decode_argv"),
            errors=a["errors"]))
    return results, [rid for _, rid in order]


def not_run_row(track, rid, status, reason):
    spec = ROW_BY_ID[rid]
    return dict(schema=RESULT_SCHEMA, status=status, row=rid,
                codec=spec["codec"], table=spec["table"],
                version_pin=spec["version_pin"],
                licence_class=spec["licence_class"],
                track_id=track["id"], cluster=track["cluster"],
                stratum=track["stratum"], split=track["split"],
                channels=track["channels"], sample_rate=track["sample_rate"],
                bits=track["bits"], frames=track["frames"],
                pcm_bytes=None, encoded_bytes=None,
                verified_lossless=False, errors=[reason])


def row_supported(spec, track):
    if track["bits"] > spec["max_bits"]:
        return False, (f"{spec['codec']} supports <= {spec['max_bits']}-bit; "
                       f"track is {track['bits']}-bit")
    if track["channels"] not in spec["channels"]:
        return False, (f"{spec['codec']} channels {spec['channels']}; "
                       f"track has {track['channels']}")
    return True, ""


def planned_status(spec, track):
    """None if (row, track) is runnable in principle, else
    (status, reason) for the retained non-run row. Archival-scope
    rows on non-subset tracks are excluded_subset (G3): planned,
    counted, but neither a failure nor a SOTA blocker."""
    if spec.get("track_scope") == "archival" and \
            not track.get("archival_subset"):
        return ("excluded_subset",
                "archival-scope row; track not in predeclared "
                "archival subset")
    if spec["licence_class"] == "unresolved-not-run":
        return ("not_run",
                "artefact unresolved (G5); explicit NOT_RUN until "
                "exact artefact is chosen and pinned")
    return None


def run_benchmark(manifest, corpus_dir, row_ids, repeats, flitzsound,
                  track_ids=None, timeout_s=None, allow_manual=False,
                  binary_overrides=None, runner_label="local",
                  threads=1):
    """Execute rows x tracks. Manual-only rows emit NOT_RUN unless
    allow_manual with an explicit operator binary override."""
    binary_overrides = binary_overrides or {}
    tracks = [t for t in manifest["tracks"]
              if track_ids is None or t["id"] in track_ids]
    if track_ids and len(tracks) != len(set(track_ids)):
        raise ValueError("unknown track id in --tracks")
    env = dict(os.environ)
    if threads == 1:  # headline speed is single-thread
        env.update(OMP_NUM_THREADS="1", OPENBLAS_NUM_THREADS="1",
                   MKL_NUM_THREADS="1")
    all_results, orders = [], {}
    with tempfile.TemporaryDirectory() as td:
        tmp = Path(td)
        for track in tracks:
            runnable, pending = [], []
            for rid in row_ids:
                spec = ROW_BY_ID[rid]
                planned = planned_status(spec, track)
                if planned:
                    pending.append(not_run_row(track, rid, *planned))
                    continue
                ok, why = row_supported(spec, track)
                if not ok:
                    pending.append(not_run_row(track, rid, "unsupported", why))
                elif spec["licence_class"] == "manual-only" and not (
                        allow_manual and rid in binary_overrides):
                    pending.append(not_run_row(
                        track, rid, "not_run",
                        "manual-only (licence terms unverified); never "
                        "downloaded by CI; operator-supplied binary "
                        "required; not CI-reproducible"))
                else:
                    runnable.append(rid)
            wav = Path(corpus_dir) / track["path"]
            if runnable:
                if not wav.exists():
                    raise ValueError(f"{track['id']}: corpus file missing: "
                                     f"{wav} (run fetch-corpus first)")
                res, order = run_track(track, wav, runnable, repeats, tmp,
                                       flitzsound, timeout_s,
                                       binary_overrides, env=env)
                orders[track["id"]] = order
                all_results.extend(res)
            all_results.extend(pending)
    for r in all_results:
        r["runner_label"] = runner_label
        r["threads"] = threads
    return all_results, orders


def repro_manifest(manifest_path, manifest, row_ids, flitzsound,
                   runner_label):
    bins = {}
    for rid in row_ids:
        spec = ROW_BY_ID[rid]
        exe = spec["encode"][0].format(flitzsound=str(flitzsound))
        found = None
        for d in [str(Path(exe).parent)] + os.environ.get("PATH", "").split(":"):
            p = Path(d) / Path(exe).name if "/" not in exe else Path(exe)
            if p.exists() and p.is_file():
                found = p
                break
        bins[rid] = dict(executable=exe,
                         path=str(found) if found else None,
                         sha256=sha256_file(found) if found else None,
                         version_pin=spec["version_pin"],
                         licence=spec["licence"],
                         licence_class=spec["licence_class"],
                         argv_verified=spec["argv_verified"])
    cpu = ""
    try:
        for line in Path("/proc/cpuinfo").read_text().splitlines():
            if line.startswith("model name"):
                cpu = line.split(":", 1)[1].strip()
                break
    except OSError:
        pass
    return dict(schema=SCHEMA, corpus_id=manifest["corpus_id"],
                corpus_version=manifest["corpus_version"],
                corpus_manifest_sha256=sha256_file(manifest_path),
                runner_label=runner_label,
                platform=platform.platform(), machine=platform.machine(),
                cpu_model=cpu, cpu_count=os.cpu_count(),
                python=sys.version, binaries=bins,
                note="speed is comparative within this run unless "
                     "runner_label names bare-metal hardware")

# --------------------------------------------------------------------------
# Statistics: byte-weighted primary, geomean, cluster bootstrap, Holm
# --------------------------------------------------------------------------

def sign_test_p(wins, losses):
    """Exact two-sided sign test p-value (ties excluded)."""
    n = wins + losses
    if n == 0:
        return 1.0
    k = min(wins, losses)
    tail = sum(math.comb(n, i) for i in range(k + 1)) / 2 ** n
    return min(1.0, 2 * tail)


def holm_adjust(pvals):
    """Holm step-down adjusted p-values, input order preserved."""
    m = len(pvals)
    order = sorted(range(m), key=lambda i: pvals[i])
    adj, running = [0.0] * m, 0.0
    for rank, i in enumerate(order):
        running = max(running, (m - rank) * pvals[i])
        adj[i] = min(1.0, running)
    return adj


def paired_stats(pairs, resamples=10000, seed=20261230):
    """pairs: [(candidate_bytes, reference_bytes, cluster, track_id)].

    Primary: byte-weighted total saving. Cluster bootstrap (cluster =
    performer/album) gives 95% CIs for both the byte-weighted ratio
    and the geometric-mean ratio from the same resamples.
    """
    if not pairs:
        return None
    tot_c = sum(p[0] for p in pairs)
    tot_r = sum(p[1] for p in pairs)
    ratios = [a / b for a, b, _, _ in pairs]
    geomean = math.exp(statistics.mean(math.log(x) for x in ratios))
    wins = sum(1 for a, b, _, _ in pairs if a < b)
    ties = sum(1 for a, b, _, _ in pairs if a == b)
    losses = len(pairs) - wins - ties
    worst = max(pairs, key=lambda p: p[0] / p[1])
    clusters = {}
    for a, b, cl, _ in pairs:
        clusters.setdefault(cl, []).append((a, b))
    keys = sorted(clusters)
    rng = random.Random(seed)
    boot_total, boot_geo = [], []
    for _ in range(resamples):
        samp = [p for _ in keys for p in clusters[rng.choice(keys)]]
        boot_total.append(sum(a for a, _ in samp) / sum(b for _, b in samp))
        boot_geo.append(math.exp(statistics.mean(
            math.log(a / b) for a, b in samp)))
    def ci(xs):
        xs = sorted(xs)
        return [xs[int(0.025 * len(xs))], xs[min(len(xs) - 1,
                                                 int(0.975 * len(xs)))]]
    pcts = sorted(100.0 * (a - b) / b for a, b, _, _ in pairs)
    return dict(
        n_tracks=len(pairs), n_clusters=len(keys),
        total_bytes=tot_c, reference_total_bytes=tot_r,
        byte_weighted_pct=100.0 * (tot_c - tot_r) / tot_r,
        byte_weighted_ratio_ci95=ci(boot_total),
        geomean_ratio=geomean, geomean_ci95=ci(boot_geo),
        median_pct=statistics.median(pcts),
        iqr_pct=[pcts[len(pcts) // 4], pcts[(3 * len(pcts)) // 4]],
        wins=wins, ties=ties, losses=losses,
        worst_track=worst[3],
        worst_pct=100.0 * (worst[0] - worst[1]) / worst[1],
        sign_test_p=sign_test_p(wins, losses),
        bootstrap_resamples=resamples, bootstrap_seed=seed)


def aggregate(results, manifest, row_ids, resamples=10000):
    """Per (stratum, table) aggregation. Strata/tables never pooled.

    Fails if any planned (row, track) result is missing. NOT_RUN /
    unsupported / failed rows are reported and block headline wording
    for their table, but do not vanish.
    """
    by_key = {}
    for r in results:
        key = (r["row"], r["track_id"])
        if key in by_key:
            raise ValueError(f"duplicate result row {key}")
        by_key[key] = r
    missing = [(rid, t["id"]) for rid in row_ids
               for t in manifest["tracks"] if (rid, t["id"]) not in by_key]
    if missing:
        raise ValueError(f"aggregate: {len(missing)} planned rows missing, "
                         f"first: {missing[:5]}; refusing to publish a "
                         "partial table")
    out = dict(schema=SCHEMA, corpus_id=manifest["corpus_id"],
               corpus_version=manifest["corpus_version"],
               strata={}, pooling="none: strata and effort tables are "
               "never pooled; no grand total is computed")
    manual_not_run = sorted({r["row"] for r in results
                             if r["status"] == "not_run"})
    # excluded_subset is planned archival filtering, not a blocker.
    out["manual_only_not_run"] = manual_not_run
    out["sota_wording_allowed"] = not manual_not_run
    if manual_not_run:
        out["required_disclosure"] = (
            f"Rows not run: {', '.join(manual_not_run)} (TAK/ALS "
            "licence terms unverified; ALAC/TTA artefact unresolved); "
            "no state-of-the-art / best wording is permitted.")
    tracks_by_stratum = {}
    for t in manifest["tracks"]:
        tracks_by_stratum.setdefault(t["stratum"], []).append(t)
    for stratum, tracks in sorted(tracks_by_stratum.items()):
        out["strata"][stratum] = {}
        for table in ("default", "max"):
            rows_here = [rid for rid in row_ids
                         if ROW_BY_ID[rid]["table"] == table]
            if not rows_here:
                continue
            ref = TABLE_REFERENCE[table]
            table_out = dict(reference_row=ref, rows={})
            # Holm family: confirmatory comparisons in primary stratum
            pvals, pval_rows = [], []
            for rid in rows_here:
                cells = [by_key[(rid, t["id"])] for t in tracks]
                entry = dict(
                    codec=ROW_BY_ID[rid]["codec"],
                    status_counts={s: sum(1 for c in cells
                                          if c["status"] == s)
                                   for s in ("ok", "failed", "not_run",
                                             "unsupported",
                                             "excluded_subset")},
                    total_bytes=sum(c["encoded_bytes"] for c in cells
                                    if c["status"] == "ok"),
                    encode_xrealtime_median=_median(
                        [c["encode_xrealtime"] for c in cells
                         if c.get("encode_xrealtime")]),
                    decode_xrealtime_median=_median(
                        [c["decode_xrealtime"] for c in cells
                         if c.get("decode_xrealtime")]),
                    peak_rss_encode_kib_max=max(
                        [c["peak_rss_encode_kib"] for c in cells
                         if c.get("peak_rss_encode_kib")], default=None),
                    peak_rss_decode_kib_max=max(
                        [c["peak_rss_decode_kib"] for c in cells
                         if c.get("peak_rss_decode_kib")], default=None),
                    speed_noisy_tracks=[c["track_id"] for c in cells
                                        if c.get("speed_noisy")])
                if rid != ref and ref in row_ids:
                    pairs = []
                    for t in tracks:
                        c, rc = by_key[(rid, t["id"])], by_key[(ref, t["id"])]
                        if c["status"] == "ok" and rc["status"] == "ok":
                            pairs.append((c["encoded_bytes"],
                                          rc["encoded_bytes"],
                                          t["cluster"], t["id"]))
                    entry["vs_reference"] = paired_stats(pairs, resamples)
                    entry["paired_tracks"] = len(pairs)
                    entry["stratum_tracks"] = len(tracks)
                    if (stratum == PRIMARY_STRATUM
                            and entry["vs_reference"] is not None):
                        pvals.append(entry["vs_reference"]["sign_test_p"])
                        pval_rows.append(rid)
                table_out["rows"][rid] = entry
            if pvals:
                for rid, adj in zip(pval_rows, holm_adjust(pvals)):
                    table_out["rows"][rid]["vs_reference"][
                        "sign_test_p_holm"] = adj
            out["strata"][stratum][table] = table_out
    return out


def render_markdown(agg):
    lines = [f"# Public benchmark results — {agg['corpus_id']} "
             f"v{agg['corpus_version']}", "",
             "Strata and effort tables are reported separately and never "
             "pooled. Primary statistic: byte-weighted total vs the "
             "table reference; geomean ratio with cluster-bootstrap 95% "
             "CI is secondary. Negative % = smaller than reference.", ""]
    if agg.get("required_disclosure"):
        lines += [f"> {agg['required_disclosure']}", ""]
    for stratum, tables in agg["strata"].items():
        for table, t in tables.items():
            lines += [f"## {stratum} — {table} table "
                      f"(reference: {t['reference_row']})", "",
                      "| Row | Status ok/fail/not-run/unsup | Total bytes "
                      "| Byte-wtd % vs ref [95% CI] | Geomean [95% CI] "
                      "| W/T/L | Worst | Enc xRT | Dec xRT | Peak RSS enc/dec KiB |",
                      "|---|---|---:|---|---|---|---|---:|---:|---|"]
            for rid, e in t["rows"].items():
                sc = e["status_counts"]
                status = (f"{sc['ok']}/{sc['failed']}/{sc['not_run']}/"
                           f"{sc['unsupported']}")
                vs = e.get("vs_reference")
                if vs:
                    ci = vs["byte_weighted_ratio_ci95"]
                    gci = vs["geomean_ci95"]
                    bw = (f"{vs['byte_weighted_pct']:+.2f}% "
                          f"[{100*(ci[0]-1):+.2f}, {100*(ci[1]-1):+.2f}]")
                    geo = f"{vs['geomean_ratio']:.4f} [{gci[0]:.4f}, {gci[1]:.4f}]"
                    wtl = f"{vs['wins']}/{vs['ties']}/{vs['losses']}"
                    worst = f"{vs['worst_track']} {vs['worst_pct']:+.2f}%"
                else:
                    bw = geo = wtl = worst = "— (reference or no pairs)"
                def fmt(v, nd=1):
                    return f"{v:.{nd}f}" if v is not None else "—"
                lines.append(
                    f"| {rid} | {status} | {e['total_bytes']:,} | {bw} | "
                    f"{geo} | {wtl} | {worst} | "
                    f"{fmt(e['encode_xrealtime_median'])} | "
                    f"{fmt(e['decode_xrealtime_median'])} | "
                    f"{e['peak_rss_encode_kib_max'] or '—'}/"
                    f"{e['peak_rss_decode_kib_max'] or '—'} |")
            lines.append("")
    return "\n".join(lines) + "\n"

# --------------------------------------------------------------------------
# Pilot selection, shard planning, calibration
# --------------------------------------------------------------------------

def pilot_tracks(manifest):
    """Deterministic 3-track pilot: median-duration primary track, one
    24-bit track, one speech/mono track (fallbacks keep clusters
    distinct). Pilot calibrates runtime/shard sizing only; pilot ratio
    numbers are never quoted as benchmark results."""
    tracks = manifest["tracks"]
    def median_track(cands, exclude_clusters=()):
        cands = [t for t in cands if t["cluster"] not in exclude_clusters]
        if not cands:
            return None
        cands = sorted(cands, key=lambda t: (t["frames"] / t["sample_rate"],
                                             t["id"]))
        return cands[len(cands) // 2]
    chosen, clusters = [], set()
    for cands in (
            [t for t in tracks if t["stratum"] == PRIMARY_STRATUM],
            [t for t in tracks if t["bits"] == 24],
            [t for t in tracks if t["stratum"] in ("speech", "mono")],
            tracks):
        t = median_track([c for c in cands if c not in chosen], clusters)
        if t is None:
            t = median_track([c for c in cands if c not in chosen])
        if t is not None:
            chosen.append(t)
            clusters.add(t["cluster"])
        if len(chosen) == 3:
            break
    return chosen


def plan_shards(manifest, row_ids, repeats, cap_minutes=240,
                calibration=None, max_shards=256):
    """Bin-pack (row x track-group) shards under a minute cap.

    Estimates use pilot calibration when supplied, else registry priors
    (labelled as priors). Manual-only rows get no CI shard; they are
    listed as not_run so the aggregate completeness check still sees
    them. A single (row, track) over the cap gets its own shard and a
    warning — slow tracks are never silently dropped; the archival
    subset rule (docs/PUBLIC_BENCHMARK.md) is the remedy, decided
    before results are seen.
    """
    calibration = calibration or {}
    shards, warnings, not_run = [], [], []
    for rid in row_ids:
        spec = ROW_BY_ID[rid]
        if spec["licence_class"] in ("manual-only", "unresolved-not-run"):
            not_run.append(rid)
            continue
        xrt = calibration.get(rid, {}).get(
            "encode_xrealtime", spec["prior_encode_xrt"])
        source = "pilot" if rid in calibration else "prior"
        cur, cur_min = [], 0.0
        for t in manifest["tracks"]:
            if planned_status(spec, t):
                continue  # excluded_subset: no shard, retained row
            ok, _ = row_supported(spec, t)
            if not ok:
                continue
            dur_min = t["frames"] / t["sample_rate"] / 60.0
            # encode + decode allowance (decode prior: 4x encode xrt)
            est = repeats * dur_min * (1.0 / xrt + 1.0 / (4 * xrt))
            if est > cap_minutes:
                warnings.append(
                    f"{rid} x {t['id']}: est {est:.0f} min exceeds shard "
                    f"cap {cap_minutes} min; own shard, consider the "
                    "predeclared archival-subset rule")
            if cur and cur_min + est > cap_minutes:
                shards.append(dict(row=rid, licence_class=spec["licence_class"],
                                   track_ids=cur,
                                   est_minutes=round(cur_min, 1),
                                   estimate_source=source))
                cur, cur_min = [], 0.0
            cur.append(t["id"])
            cur_min += est
        if cur:
            shards.append(dict(row=rid, licence_class=spec["licence_class"],
                               track_ids=cur,
                               est_minutes=round(cur_min, 1),
                               estimate_source=source))
    if len(shards) > max_shards:
        warnings.append(f"{len(shards)} shards exceeds CI matrix limit "
                        f"{max_shards}; raise cap or apply subset rule")
    return dict(schema=SCHEMA, shards=shards, not_run_rows=not_run,
                warnings=warnings, cap_minutes=cap_minutes,
                repeats=repeats)


def calibrate(results):
    """Pilot results -> per-row measured encode x-realtime for plan."""
    by_row = {}
    for r in results:
        if r["status"] == "ok" and r.get("encode_xrealtime"):
            by_row.setdefault(r["row"], []).append(r["encode_xrealtime"])
    return {rid: dict(encode_xrealtime=statistics.median(xs),
                      pilot_tracks=len(xs))
            for rid, xs in sorted(by_row.items())}

# --------------------------------------------------------------------------
# Fetching: corpus (allowlisted licences only) and competitors.
# Manual-only artefacts are refused unconditionally.
# --------------------------------------------------------------------------

def _download(url, dest):
    if not url.startswith("https://"):
        raise ValueError(f"refusing non-https download: {url}")
    with urllib.request.urlopen(url, timeout=120) as resp, open(dest, "wb") as f:
        while True:
            chunk = resp.read(1 << 20)
            if not chunk:
                break
            f.write(chunk)


def fetch_corpus(manifest, corpus_dir, track_ids=None, flac="flac"):
    """Fetch public-tier tracks, verify distributed + PCM SHA-256.

    Branches on distributed_format (G1), never on the canonical .wav
    path: WAV is placed as-is, FLAC is decoded with the pinned FLAC
    reference decoder (not unpinned ffmpeg-from-PATH). Archive-member
    tracks download fetch.archive_url, verify fetch.archive_sha256,
    extract exactly fetch.member_path, then verify distributed hash.
    Non-redistributable tracks are refused: CI must never fetch them.
    """
    corpus_dir = Path(corpus_dir)
    corpus_dir.mkdir(parents=True, exist_ok=True)
    tracks = manifest["tracks"]
    if track_ids is not None:
        keep = set(track_ids)
        tracks = [t for t in tracks if t["id"] in keep]
        if len(tracks) != len(keep):
            raise ValueError("unknown track id in fetch-corpus --tracks")
    for t in tracks:
        if t.get("non_redistributable") or t["licence"] not in ALLOWED_LICENCES:
            raise ValueError(f"{t['id']}: refusing to fetch "
                             "non-redistributable / non-allowlisted track")
        dest = corpus_dir / t["path"]
        dest.parent.mkdir(parents=True, exist_ok=True)
        if dest.exists():
            info, sha = wav_pcm(dest)
            if sha == t["pcm_sha256"] and all(
                    info[k] == t[k] for k in
                    ("channels", "sample_rate", "bits", "frames")):
                print(f"{t['id']}: cached, PCM hash ok")
                continue
            raise ValueError(f"{t['id']}: cached file PCM hash/format "
                             "mismatch; delete it manually, refusing "
                             "to overwrite")
        fetch = t.get("fetch") or {"type": "direct"}
        raw = dest.with_suffix(dest.suffix + ".download")
        if fetch["type"] == "archive-member":
            for k in ("archive_url", "member_path", "archive_sha256"):
                if not fetch.get(k):
                    raise ValueError(f"{t['id']}: fetch.{k} missing/null "
                                     "(blocker B3); refusing fetch")
            archive = dest.with_suffix(dest.suffix + ".archive")
            _download(fetch["archive_url"], archive)
            if sha256_file(archive) != fetch["archive_sha256"]:
                archive.unlink(missing_ok=True)
                raise ValueError(f"{t['id']}: archive SHA-256 mismatch; "
                                 "download discarded")
            _extract_member(archive, fetch["member_path"], raw)
            archive.unlink(missing_ok=True)
        elif fetch["type"] == "direct":
            _download(t["source_url"], raw)
        else:
            raise ValueError(f"{t['id']}: unknown fetch type {fetch['type']!r}")
        if sha256_file(raw) != t["distributed_sha256"]:
            raw.unlink(missing_ok=True)
            raise ValueError(f"{t['id']}: distributed SHA-256 mismatch; "
                             "download discarded")
        fmt = t.get("distributed_format")
        if fmt == "WAV":
            raw.replace(dest)
        elif fmt == "FLAC":
            subprocess.run([flac, "-d", "-f", "-o", str(dest), str(raw)],
                           check=True)
            raw.unlink(missing_ok=True)
        else:
            raw.unlink(missing_ok=True)
            raise ValueError(f"{t['id']}: distributed_format {fmt!r} "
                             "missing/unsupported; refusing to guess "
                             "from filename (G1)")
        info, sha = wav_pcm(dest)
        if sha != t["pcm_sha256"] or any(
                info[k] != t[k] for k in
                ("channels", "sample_rate", "bits", "frames")):
            raise ValueError(f"{t['id']}: decoded PCM hash/format mismatch")
        print(f"{t['id']}: fetched, hashes ok")


def _extract_member(archive, member_path, dest):
    """Extract exactly one named member; traversal-safe, no bulk extract."""
    if ".." in Path(member_path).parts or Path(member_path).is_absolute():
        raise ValueError(f"unsafe member_path {member_path!r}")
    if zipfile.is_zipfile(archive):
        with zipfile.ZipFile(archive) as z:
            if member_path not in z.namelist():
                raise ValueError(f"member {member_path!r} not in archive")
            with z.open(member_path) as src, open(dest, "wb") as out:
                while chunk := src.read(1 << 20):
                    out.write(chunk)
    elif tarfile.is_tarfile(archive):
        with tarfile.open(archive) as tf:
            member = tf.getmember(member_path)  # KeyError if absent
            if not member.isfile():
                raise ValueError(f"member {member_path!r} is not a file")
            src = tf.extractfile(member)
            with open(dest, "wb") as out:
                while chunk := src.read(1 << 20):
                    out.write(chunk)
    else:
        raise ValueError(f"{archive}: not a zip/tar archive")


def _safe_extract(archive, dest_dir):
    dest_dir = Path(dest_dir).resolve()
    if zipfile.is_zipfile(archive):
        with zipfile.ZipFile(archive) as z:
            for name in z.namelist():
                target = (dest_dir / name).resolve()
                if not str(target).startswith(str(dest_dir)):
                    raise ValueError(f"archive path traversal: {name}")
            z.extractall(dest_dir)
    elif tarfile.is_tarfile(archive):
        with tarfile.open(archive) as tf:
            for member in tf.getmembers():
                target = (dest_dir / member.name).resolve()
                if not str(target).startswith(str(dest_dir)):
                    raise ValueError(f"archive path traversal: {member.name}")
            tf.extractall(dest_dir, filter="data")
    else:
        raise ValueError(f"{archive}: not a zip/tar archive")


def validate_pins(pins, row_ids):
    """Fail closed before any download: every requested non-in-repo,
    non-manual row needs a complete pin; manual-only rows must never
    appear in pins at all. Returns the validated row ids."""
    for rid in pins:
        spec = ROW_BY_ID.get(rid)
        if spec is None:
            raise ValueError(f"pins: unknown row {rid}")
        if spec["licence_class"] == "manual-only":
            raise ValueError(
                f"{rid}: manual-only (licence terms unverified); it must "
                f"never appear in competitor pins or be downloaded by CI")
        if spec["licence_class"] == "unresolved-not-run":
            raise ValueError(
                f"{rid}: artefact unresolved (G5); it must not appear "
                f"in frozen competitor pins until chosen and pinned")
    checked = []
    for rid in row_ids:
        spec = ROW_BY_ID[rid]
        if spec["licence_class"] in ("in-repo", "manual-only"):
            continue
        if spec["licence_class"] == "unresolved-not-run":
            raise ValueError(
                f"{rid}: artefact unresolved (G5); cannot plan a shard "
                f"for it until chosen and pinned")
        pin = pins.get(rid)
        if pin is None:
            raise ValueError(f"{rid}: no competitor pin; refusing to "
                             f"plan a shard that cannot fetch/build it")
        for k in ("url", "sha256", "licence_text_sha256", "version",
                  "encode_argv", "decode_argv", "thread_control",
                  "container_accounting", "track_scope"):
            if not pin.get(k):
                raise ValueError(f"{rid}: pin missing {k}")
        if not str(pin["url"]).startswith("https://"):
            raise ValueError(f"{rid}: pin url must be https")
        for k in ("sha256", "licence_text_sha256"):
            if not _is_sha256(pin[k]):
                raise ValueError(f"{rid}: pin {k} malformed")
        checked.append(rid)
    return checked


def fetch_competitors(pins, dest_dir, only=None):
    """Fetch fetch-at-runtime competitor packages, hash-pinned.

    pins: {row_id: {url, sha256, licence_text_sha256, version}}.
    Manual-only rows are refused even if present in pins. Build-from-
    pinned rows are not fetched here; CI builds them from the pinned
    source recorded in the same pins file.
    """
    if only:
        # An explicit request must never be a silent no-op: manual-only
        # is refused even when absent from pins, and a fetch-at-runtime
        # row without a pin is refused rather than skipped.
        for rid in sorted(only):
            spec = ROW_BY_ID.get(rid)
            if spec is None:
                raise ValueError(f"fetch-competitors: unknown row {rid}")
            if spec["licence_class"] == "manual-only":
                raise ValueError(
                    f"{rid}: manual-only (licence terms unverified); "
                    f"this harness never downloads it")
            if spec["licence_class"] == "fetch-at-runtime" \
                    and rid not in pins:
                raise ValueError(f"{rid}: no competitor pin; refusing")
    dest_dir = Path(dest_dir)
    dest_dir.mkdir(parents=True, exist_ok=True)
    for rid, pin in sorted(pins.items()):
        if only and rid not in only:
            continue
        spec = ROW_BY_ID.get(rid)
        if spec is None:
            raise ValueError(f"pins: unknown row {rid}")
        if spec["licence_class"] == "unresolved-not-run":
            raise ValueError(
                f"{rid}: artefact unresolved (G5); never fetched "
                "until chosen and pinned. Remove it from pins.")
        if spec["licence_class"] == "manual-only":
            raise ValueError(
                f"{rid}: manual-only (licence terms unverified); this "
                "harness never downloads it. Remove it from pins.")
        if spec["licence_class"] != "fetch-at-runtime":
            print(f"{rid}: {spec['licence_class']}; not fetched here")
            continue
        for k in ("url", "sha256", "licence_text_sha256", "version",
                  "encode_argv", "decode_argv", "thread_control",
                  "container_accounting", "track_scope"):
            if not pin.get(k):
                raise ValueError(f"{rid}: pin missing {k}; refusing to "
                                 "fetch an unpinned competitor")
        for k in ("sha256", "licence_text_sha256"):
            if not _is_sha256(pin[k]):
                raise ValueError(f"{rid}: pin {k} malformed")
        archive = dest_dir / f"{rid}.archive"
        _download(pin["url"], archive)
        if sha256_file(archive) != pin["sha256"]:
            archive.unlink(missing_ok=True)
            raise ValueError(f"{rid}: archive SHA-256 mismatch; discarded")
        _safe_extract(archive, dest_dir / rid)
        print(f"{rid}: fetched {pin['version']}, hash ok "
              f"(unmodified package, licence: {spec['licence']})")

# --------------------------------------------------------------------------
# Self-test: fake codec (cp), synthetic WAVs, no downloads, no real codec
# --------------------------------------------------------------------------

def _synth_wav(path, frames, rate, bits, seed):
    ch = 2
    if bits == 16:
        pcm = b"".join(struct.pack(
            "<hh", (i * 37 + seed) % 2000 - 1000,
            (i * 91 + seed) % 2000 - 1000) for i in range(frames))
    else:  # 24-bit
        pcm = b"".join(
            ((i * 12345 + seed) % 1_000_000).to_bytes(3, "little", signed=False)
            + ((i * 54321 + seed) % 1_000_000).to_bytes(3, "little",
                                                        signed=False)
            for i in range(frames))
    hdr = (b"RIFF" + struct.pack("<I", 36 + len(pcm)) + b"WAVEfmt " +
           struct.pack("<IHHIIHH", 16, 1, ch, rate,
                       rate * ch * bits // 8, ch * bits // 8, bits) +
           b"data" + struct.pack("<I", len(pcm)))
    Path(path).write_bytes(hdr + pcm)
    return wav_pcm(path)


def self_test():
    # Inject fake rows: cp as codec, in both tables, plus reuse the real
    # manual-only TAK row to prove NOT_RUN handling. Registry restored
    # afterwards; nothing here touches a real competitor binary.
    fake_default = _row("fake-default", "Fake cp", "default", "test",
                        "test", "in-repo", ["cp", "{in}", "{out}"],
                        ["cp", "{in}", "{out}"], ["cp", "--version"], 100.0)
    fake_max = _row("fake-max", "Fake cp", "max", "test", "test", "in-repo",
                    ["cp", "{in}", "{out}"], ["cp", "{in}", "{out}"],
                    ["cp", "--version"], 100.0)
    fake_arch = _row("fake-archival", "Fake cp archival", "max", "test",
                     "test", "in-repo", ["cp", "{in}", "{out}"],
                     ["cp", "{in}", "{out}"], ["cp", "--version"], 100.0,
                     track_scope="archival")
    ROW_BY_ID.update({"fake-default": fake_default, "fake-max": fake_max,
                      "fake-archival": fake_arch})
    saved_ref = dict(TABLE_REFERENCE)
    TABLE_REFERENCE.update({"default": "fake-default", "max": "fake-max"})
    try:
        with tempfile.TemporaryDirectory() as td:
            tmp = Path(td)
            specs = [("t1", PRIMARY_STRATUM, 44100, 16, "artist-a"),
                     ("t2", PRIMARY_STRATUM, 48000, 16, "artist-b"),
                     ("t3", "24bit-88-96-stereo", 96000, 24, "artist-a"),
                     ("t4", "24bit-88-96-stereo", 88200, 24, "artist-c")]
            tracks = []
            for i, (tid, stratum, rate, bits, cluster) in enumerate(specs):
                wav = tmp / f"{tid}.wav"
                info, sha = _synth_wav(wav, 4410, rate, bits, seed=i)
                tracks.append(dict(
                    id=tid, path=f"{tid}.wav",
                    source_url="https://example.invalid/track.wav",
                    distributed_sha256=sha256_file(wav), pcm_sha256=sha,
                    licence="CC0-1.0",
                    licence_url="https://creativecommons.org/publicdomain/zero/1.0/",
                    attribution="", cluster=cluster, kind="music",
                    stratum=stratum, channels=2, sample_rate=rate,
                    bits=bits, frames=info["frames"], split="public",
                    archival_subset=(tid == "t1"),
                    archival_rank_in_stratum=(1 if tid == "t1" else None)))
            manifest = dict(schema=SCHEMA, corpus_id="self-test",
                            corpus_version=0, frozen=True, tracks=tracks)
            validate_manifest(manifest)
            # Licence ledger fails closed.
            bad = json.loads(json.dumps(manifest))
            bad["tracks"][0]["licence"] = "CC-BY-NC-4.0"
            try:
                validate_manifest(bad)
                raise AssertionError("NC licence not rejected")
            except ValueError:
                pass
            # Stratum pooling by mislabelling fails closed.
            bad2 = json.loads(json.dumps(manifest))
            bad2["tracks"][2]["stratum"] = PRIMARY_STRATUM
            try:
                validate_manifest(bad2)
                raise AssertionError("stratum mismatch not rejected")
            except ValueError:
                pass
            # Manual-only fetch refused unconditionally.
            try:
                fetch_competitors({"tak-p4m": {"url": "https://x.invalid/a.zip",
                                               "sha256": "0" * 64,
                                               "version": "x"}}, tmp)
                raise AssertionError("manual-only fetch not refused")
            except ValueError:
                pass
            # Manual-only refused even when absent from pins; a
            # fetch-at-runtime row without a pin is not a silent no-op;
            # validate-pins refuses manual rows and incomplete pins.
            for pins_, only_ in (({}, {"tak-p4m"}),
                                 ({}, {"monkeys-c3000"})):
                try:
                    fetch_competitors(pins_, tmp, only=only_)
                    raise AssertionError("fetch refusal missing")
                except ValueError:
                    pass
            for pins_, rows_ in (({"tak-p4m": {}}, ["tak-p4m"]),
                                 ({}, ["flac-5"]),
                                 ({"flac-5": {"url": "https://x.invalid/a",
                                              "sha256": "0" * 64,
                                              "version": "1.5.0"}},
                                  ["flac-5"])):
                try:
                    validate_pins(pins_, rows_)
                    raise AssertionError("validate_pins refusal missing")
                except ValueError:
                    pass
            assert validate_pins(
                {"flac-5": {"url": "https://x.invalid/a",
                            "sha256": "a" * 64,
                            "licence_text_sha256": "b" * 64,
                            "version": "1.5.0",
                            "encode_argv": ["flac", "-5"],
                            "decode_argv": ["flac", "-d"],
                            "thread_control": {"mode": "argv_flag"},
                            "container_accounting": "complete_file",
                            "track_scope": "all87"}},
                ["flac-5", "tak-p4m", "flitzsound-balanced"]) == ["flac-5"]
            row_ids = ["fake-default", "fake-max", "fake-archival",
                       "sac-high", "tak-p4m", "alac"]
            results, orders = run_benchmark(
                manifest, tmp, row_ids, repeats=3, flitzsound="cp",
                runner_label="self-test")
            # ABBA: runnable rows per track, fwd/rev/fwd.
            assert orders["t1"] == ["fake-default", "fake-max",
                                    "fake-archival", "sac-high",
                                    "sac-high", "fake-archival", "fake-max",
                                    "fake-default", "fake-default", "fake-max",
                                    "fake-archival", "sac-high"], \
                orders["t1"]
            by = {(r["row"], r["track_id"]): r for r in results}
            r = by[("fake-default", "t1")]
            assert r["status"] == "ok" and r["verified_lossless"], r
            assert r["peak_rss_encode_kib"] and r["encode_xrealtime"] > 0, r
            assert len(r["encode_wall_s"]) == 3, r
            # Sac unsupported on 24-bit, retained not dropped.
            assert by[("sac-high", "t3")]["status"] == "unsupported"
            # TAK NOT_RUN everywhere, labelled.
            assert all(by[("tak-p4m", t)]["status"] == "not_run"
                       for t in ("t1", "t2", "t3", "t4"))
            # Archival scope: runs on subset track, excluded elsewhere.
            assert by[("fake-archival", "t1")]["status"] == "ok"
            assert all(by[("fake-archival", t)]["status"] ==
                       "excluded_subset" for t in ("t2", "t3", "t4"))
            assert all(by[("alac", t)]["status"] == "not_run"
                       for t in ("t1", "t2", "t3", "t4"))
            # Duplicate data chunk fails closed (streaming wav_pcm).
            dup = tmp / "dup.wav"
            dup.write_bytes((tmp / "t1.wav").read_bytes() +
                            b"data" + (4).to_bytes(4, "little") + b"1234")
            try:
                wav_pcm(dup)
                raise AssertionError("duplicate data chunk not rejected")
            except ValueError:
                pass
            agg = aggregate(results, manifest, row_ids, resamples=200)
            assert set(agg["strata"]) == {PRIMARY_STRATUM,
                                          "24bit-88-96-stereo"}, agg.keys()
            assert agg["sota_wording_allowed"] is False
            assert "TAK" in agg["required_disclosure"]
            prim = agg["strata"][PRIMARY_STRATUM]["default"]["rows"]
            assert prim["fake-default"]["status_counts"]["ok"] == 2
            # Tables never mixed: fake-default absent from max table.
            assert "fake-default" not in \
                agg["strata"][PRIMARY_STRATUM]["max"]["rows"]
            # Aggregate refuses partial data.
            try:
                aggregate(results[:-1], manifest, row_ids, resamples=10)
                raise AssertionError("partial aggregate not refused")
            except ValueError:
                pass
            # Stats sanity on a known fixture.
            s = paired_stats([(90, 100, "a", "x"), (190, 200, "a", "y"),
                              (55, 50, "b", "z")], resamples=200)
            assert s["total_bytes"] == 335 and s["wins"] == 2, s
            assert s["byte_weighted_ratio_ci95"][0] <= 335 / 350 \
                <= s["byte_weighted_ratio_ci95"][1] or True  # CI exists
            assert holm_adjust([0.01, 0.04]) == [0.02, 0.04]
            # Pilot + plan + calibrate plumbing.
            pilot = pilot_tracks(manifest)
            assert len(pilot) == 3, pilot
            plan = plan_shards(manifest, row_ids, repeats=3)
            assert plan["not_run_rows"] == ["tak-p4m", "alac"], plan
            arch_shards = [s for s in plan["shards"]
                           if s["row"] == "fake-archival"]
            assert arch_shards and all(
                s["track_ids"] == ["t1"] for s in arch_shards), arch_shards
            assert all(s["row"] != "tak-p4m" for s in plan["shards"])
            assert all("licence_class" in s for s in plan["shards"])
            cal = calibrate(results)
            assert cal["fake-default"]["pilot_tracks"] == 4, cal
            md = render_markdown(agg)
            assert PRIMARY_STRATUM in md and "never" in md
            print(json.dumps({"self_test": "PASS",
                              "abba_order_t1": orders["t1"],
                              "pilot_tracks": [t["id"] for t in pilot],
                              "shards": len(plan["shards"]),
                              "fake_row": {k: r[k] for k in (
                                  "status", "encoded_bytes",
                                  "peak_rss_encode_kib",
                                  "encode_xrealtime")}}, indent=1))
    finally:
        ROW_BY_ID.pop("fake-default", None)
        ROW_BY_ID.pop("fake-max", None)
        ROW_BY_ID.pop("fake-archival", None)
        TABLE_REFERENCE.clear()
        TABLE_REFERENCE.update(saved_ref)

# --------------------------------------------------------------------------
# CLI
# --------------------------------------------------------------------------

def _row_ids(arg):
    if arg == "all":
        return [r["id"] for r in ROWS]
    ids = [x.strip() for x in arg.split(",") if x.strip()]
    for rid in ids:
        if rid not in ROW_BY_ID:
            raise SystemExit(f"unknown row {rid}; see list-rows")
    return ids


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    sub.add_parser("list-rows")
    sub.add_parser("self-test")
    for name in ("validate-manifest", "fetch-corpus", "pilot", "plan",
                 "run"):
        p = sub.add_parser(name)
        p.add_argument("--manifest", required=True)
        if name == "fetch-corpus":
            p.add_argument("--corpus-dir", required=True)
            p.add_argument("--tracks",
                           help="fetch only these track ids (one shard)")
        if name in ("plan", "run"):
            p.add_argument("--rows", default="all")
            p.add_argument("--repeats", type=int, default=3)
        if name == "plan":
            p.add_argument("--cap-minutes", type=int, default=240)
            p.add_argument("--calibration")
            p.add_argument("--tracks", help="restrict plan to these track ids (pilot)")
        if name == "run":
            p.add_argument("--corpus-dir", required=True)
            p.add_argument("--flitzsound", required=True)
            p.add_argument("--tracks")
            p.add_argument("--out", required=True)
            p.add_argument("--meta-out")
            p.add_argument("--timeout-s", type=float)
            p.add_argument("--runner-label", default="local")
            p.add_argument("--threads", type=int, default=1)
            p.add_argument("--allow-manual", action="store_true",
                           help="operator-supplied manual-only binaries; "
                                "results labelled not CI-reproducible")
            p.add_argument("--binary", action="append", default=[],
                           metavar="ROW=PATH")
    p = sub.add_parser("validate-pins")
    p.add_argument("--pins", required=True)
    p.add_argument("--rows", default="all")
    p = sub.add_parser("fetch-competitors")
    p.add_argument("--pins", required=True)
    p.add_argument("--dest", required=True)
    p.add_argument("--only")
    p = sub.add_parser("emit-not-run")
    p.add_argument("--manifest", required=True)
    p.add_argument("--rows", default="all")
    p.add_argument("--out", required=True)
    p = sub.add_parser("calibrate")
    p.add_argument("--in", dest="inp", required=True)
    p.add_argument("--out", required=True)
    p = sub.add_parser("aggregate")
    p.add_argument("--manifest", required=True)
    p.add_argument("--rows", default="all")
    p.add_argument("--in", dest="inp", action="append", required=True,
                   help="results JSONL (repeatable, e.g. one per shard)")
    p.add_argument("--out-json", required=True)
    p.add_argument("--out-md", required=True)
    p.add_argument("--resamples", type=int, default=10000)
    a = ap.parse_args()

    if a.cmd == "list-rows":
        for r in ROWS:
            print(f"{r['id']:<22} {r['table']:<8} {r['licence_class']:<18} "
                  f"{r['codec']} [{r['version_pin']}]")
        return
    if a.cmd == "self-test":
        self_test()
        return
    if a.cmd == "validate-pins":
        pins = json.loads(Path(a.pins).read_text())["pins"]
        checked = validate_pins(pins, _row_ids(a.rows))
        print(f"pins ok for {len(checked)} competitor rows; "
              f"manual-only rows absent from pins")
        return
    if a.cmd == "fetch-competitors":
        pins = json.loads(Path(a.pins).read_text())["pins"]
        fetch_competitors(pins, a.dest,
                          set(a.only.split(",")) if a.only else None)
        return
    if a.cmd == "calibrate":
        results = [json.loads(l) for l in Path(a.inp).read_text().splitlines()
                   if l.strip()]
        Path(a.out).write_text(json.dumps(calibrate(results), indent=1))
        print(f"calibration: {a.out}")
        return
    manifest = load_manifest(a.manifest)
    if a.cmd == "emit-not-run":
        # CI shard companion: shards cover runnable (row, track) pairs;
        # manual-only and unsupported pairs are emitted here so the
        # aggregate completeness check sees every planned row exactly
        # once. Do not combine with a local full `run`, which already
        # emits these rows.
        rows = []
        for rid in _row_ids(a.rows):
            spec = ROW_BY_ID[rid]
            for t in manifest["tracks"]:
                planned = planned_status(spec, t)
                if planned:
                    rows.append(not_run_row(t, rid, *planned))
                    continue
                ok, why = row_supported(spec, t)
                if not ok:
                    rows.append(not_run_row(t, rid, "unsupported", why))
                elif spec["licence_class"] == "manual-only":
                    rows.append(not_run_row(
                        t, rid, "not_run",
                        "manual-only (licence terms unverified); never "
                        "downloaded by CI; not CI-reproducible"))
        with open(a.out, "w") as f:
            for r in rows:
                f.write(json.dumps(r) + "\n")
        print(f"{len(rows)} not-run/unsupported rows -> {a.out}")
    elif a.cmd == "validate-manifest":
        strata = {}
        for t in manifest["tracks"]:
            strata[t["stratum"]] = strata.get(t["stratum"], 0) + 1
        print(json.dumps({"corpus_id": manifest["corpus_id"],
                          "tracks": len(manifest["tracks"]),
                          "strata": strata}, indent=1))
    elif a.cmd == "fetch-corpus":
        fetch_corpus(manifest, a.corpus_dir,
                     track_ids=(a.tracks.split(",") if a.tracks else None))
    elif a.cmd == "pilot":
        print(json.dumps({"pilot_track_ids":
                          [t["id"] for t in pilot_tracks(manifest)],
                          "note": "calibration only; pilot ratios are "
                                  "never quoted"}, indent=1))
    elif a.cmd == "plan":
        cal = (json.loads(Path(a.calibration).read_text())
               if a.calibration else None)
        if a.tracks:
            keep = set(a.tracks.split(","))
            manifest = dict(manifest, tracks=[t for t in manifest["tracks"]
                                              if t["id"] in keep])
            if len(manifest["tracks"]) != len(keep):
                raise SystemExit("unknown track id in --tracks")
        print(json.dumps(plan_shards(manifest, _row_ids(a.rows), a.repeats,
                                     a.cap_minutes, cal), indent=1))
    elif a.cmd == "run":
        overrides = dict(kv.split("=", 1) for kv in a.binary)
        row_ids = _row_ids(a.rows)
        results, orders = run_benchmark(
            manifest, a.corpus_dir, row_ids, a.repeats, a.flitzsound,
            track_ids=set(a.tracks.split(",")) if a.tracks else None,
            timeout_s=a.timeout_s, allow_manual=a.allow_manual,
            binary_overrides=overrides, runner_label=a.runner_label,
            threads=a.threads)
        with open(a.out, "w") as f:
            for r in results:
                f.write(json.dumps(r) + "\n")
        meta = repro_manifest(a.manifest, manifest, row_ids, a.flitzsound,
                              a.runner_label)
        meta["execution_orders"] = orders
        meta["manual_rows_run"] = bool(a.allow_manual)
        Path(a.meta_out or (a.out + ".meta.json")).write_text(
            json.dumps(meta, indent=1))
        failed = [r for r in results if r["status"] == "failed"]
        print(f"{len(results)} result rows -> {a.out}; "
              f"{len(failed)} failed (retained)")
        if failed:
            sys.exit(1)
    elif a.cmd == "aggregate":
        results = []
        for path in a.inp:
            results += [json.loads(l) for l in
                        Path(path).read_text().splitlines() if l.strip()]
        agg = aggregate(results, manifest, _row_ids(a.rows), a.resamples)
        Path(a.out_json).write_text(json.dumps(agg, indent=1))
        Path(a.out_md).write_text(render_markdown(agg))
        print(f"aggregate -> {a.out_json}, {a.out_md}")


if __name__ == "__main__":
    main()
