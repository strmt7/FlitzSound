#!/usr/bin/env python3
"""Negative/positive tests for the public-benchmark draft fixes
(D1-D4 + G1-G6, wave393). Synthetic
fixtures only; no corpus audio, no downloads (fetch _download is
monkeypatched to copy local fixtures)."""
import copy, hashlib, json, struct, sys, tarfile, tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import bench_public as bp          # noqa: E402
import validate_bench_public_draft as vd        # noqa: E402
import jsonschema                  # noqa: E402

BENCH = HERE.parent / "bench"
M = json.loads((BENCH / "corpus-public.validation87.draft.json").read_text())
S = json.loads((BENCH / "corpus-public.schema.draft.json").read_text())
P = json.loads((BENCH / "competitor-pins.draft.json").read_text())
V = jsonschema.Draft202012Validator(S)
passed = []


def check(name, cond):
    assert cond, name
    passed.append(name)


def schema_bad(name, mutate):
    m = copy.deepcopy(M); mutate(m)
    check(f"schema rejects {name}", bool(list(V.iter_errors(m))))


def validator_bad(name, mutate, pins=False):
    errors, blockers = [], []
    if pins:
        p = copy.deepcopy(P); mutate(p)
        vd.validate_pins(p, False, errors, blockers)
    else:
        m = copy.deepcopy(M); mutate(m)
        vd.validate_manifest(m, False, errors, blockers)
    check(f"validator rejects {name}", bool(errors))


# D1 wording
check("D1 no heldout_read claim", "heldout_read" not in json.dumps(M))
check("D1 metadata-read disclosed",
      M["_draft"]["all_split_performer_metadata_read_for_bucketing"] is True)
check("draft validates schema", not list(V.iter_errors(M)))

# D2 mutations (wave392 list)
schema_bad("frozen:true with nulls+draft",
           lambda m: m.update(frozen=True))
schema_bad("split heldout", lambda m: m["tracks"][0].update(split="heldout"))
schema_bad("bucket 0", lambda m: m["tracks"][0].update(split_bucket=0))
schema_bad("wasted_bits 7", lambda m: m["tracks"][0].update(wasted_bits=7))
schema_bad("bits 32", lambda m: m["tracks"][0].update(bits=32))
schema_bad("channels 8", lambda m: m["tracks"][0].update(channels=8))
schema_bad("archival true rank null",
           lambda m: m["tracks"][0].update(archival_subset=True,
                                           archival_rank_in_stratum=None)
           if not m["tracks"][0]["archival_subset"] else
           m["tracks"][0].update(archival_rank_in_stratum=None))
schema_bad("duplicate track appended",
           lambda m: m["tracks"].append(copy.deepcopy(m["tracks"][0])))
schema_bad("path ..wav", lambda m: m["tracks"][0].update(path="..wav"))
schema_bad("direct fetch with archive fields",
           lambda m: [t.update(fetch={"type": "direct",
                                      "archive_url": "https://x.invalid/a"})
                      for t in m["tracks"] if t["fetch"]["type"] == "direct"][:1])
schema_bad("stereo stratum mono channels",
           lambda m: [t.update(channels=1) for t in m["tracks"]
                      if t["stratum"] == "primary-16bit-44-48-stereo"][:1])
schema_bad("missing explicit zero per-source",
           lambda m: m["split_rule"]["validation_rows_per_source"].pop(
               "extra3-manifest.json"))
validator_bad("duplicate id (validator)",
              lambda m: m["tracks"][1].update(id=m["tracks"][0]["id"],
                                              path=m["tracks"][0]["path"]))
validator_bad("archival flag flipped",
              lambda m: m["tracks"][0].update(
                  archival_subset=not m["tracks"][0]["archival_subset"],
                  archival_rank_in_stratum=(
                      None if m["tracks"][0]["archival_subset"] else 99)))

# D4 test vectors recompute from hex spec alone
tv = M["canonical_pcm"]["canonical_identity_sha256"]["test_vector"]
prefix = bytes.fromhex(
    M["canonical_pcm"]["canonical_identity_sha256"]["prefix_hex"])
hdr = b"".join(struct.pack(">Q", tv[k]) for k in
               ("sample_rate", "channels", "bits", "frames"))
check("D4 identity vector",
      hashlib.sha256(prefix + hdr + bytes.fromhex(tv["pcm_hex"])
                     ).hexdigest() == tv["canonical_identity_sha256"])
av = M["archival_subset_rule"]["test_vector"]
check("D4 archival vector",
      hashlib.sha256(b"flitzsound-validation87-archival-v1" +
                     bytes.fromhex(M["archival_subset_rule"]
                                   ["separator_hex"]) +
                     av["track_id"].encode()).hexdigest()
      == av["rank_sha256"])

# D3/G4/G5/G6 pins
check("pins rows complete", set(P["pins"]) == {
    r["id"] for r in bp.ROWS if r["licence_class"] not in
    ("manual-only", "in-repo")})
for rid, row in P["pins"].items():
    spec = bp.ROW_BY_ID[rid]
    if row["encode_argv"] is not None:
        check(f"pins argv == harness argv {rid}",
              row["encode_argv"] == spec["encode"]
              and row["decode_argv"] == spec["decode"])
    check(f"pins scope == harness scope {rid}",
          (row["track_scope"] == "archival28")
          == (spec["track_scope"] == "archival"))
check("wavpack no-threads pinned",
      all("--no-threads" in P["pins"][r]["encode_argv"]
          for r in ("wavpack-h", "wavpack-hhx4", "wavpack-hhx6")))
validator_bad("manual-only in pins",
              lambda p: p["pins"].update({"tak-p4m": {}}), pins=True)
validator_bad("optimfrog http url no exception",
              lambda p: p["pins"]["optimfrog-max"].update(
                  url="http://example.invalid/ofr.zip"), pins=True)
validator_bad("missing sac-best row",
              lambda p: p["pins"].pop("sac-best"), pins=True)
validator_bad("row without argv field",
              lambda p: p["pins"]["flac-8"].pop("encode_argv"), pins=True)
errors, blockers = [], []
vd.validate_pins(P, True, errors, blockers)
check("pins refuse frozen", bool(errors) and bool(blockers))

# G1/G2 fetch + wav fixtures
with tempfile.TemporaryDirectory() as td:
    td = Path(td)
    wav = td / "src.wav"
    info, sha = bp._synth_wav(wav, 4410, 44100, 16, seed=7)
    fake_flac = td / "fake-flac"
    fake_flac.write_text("#!/bin/sh\n# args: -d -f -o OUT IN ; IN is wav bytes\n"
                         "cp \"$5\" \"$4\"\n")
    fake_flac.chmod(0o755)
    distributed = wav.read_bytes()  # stand-in FLAC bytes, hash-pinned
    track = dict(id="fx1", path="fx1.wav",
                 source_url="https://example.invalid/fx1.flac",
                 distributed_sha256=hashlib.sha256(distributed).hexdigest(),
                 distributed_format="FLAC", pcm_sha256=sha,
                 licence="CC0-1.0",
                 licence_url="https://creativecommons.org/publicdomain/zero/1.0/",
                 attribution="x", cluster="c", kind="music",
                 stratum="primary-16bit-44-48-stereo", channels=2,
                 sample_rate=44100, bits=16, frames=info["frames"],
                 split="validation", fetch={"type": "direct"})
    manifest = dict(schema=bp.SCHEMA, corpus_id="fx", corpus_version=1,
                    frozen=True, tracks=[track])
    orig = bp._download
    bp._download = lambda url, dest: Path(dest).write_bytes(distributed)
    try:
        bp.fetch_corpus(manifest, td / "corpus", flac=str(fake_flac))
    finally:
        bp._download = orig
    check("G1 FLAC branch decodes (not renamed to .wav)",
          (td / "corpus/fx1.wav").exists()
          and bp.wav_pcm(td / "corpus/fx1.wav")[1] == sha)
    # archive-member fetch
    arc = td / "a.tar.gz"
    with tarfile.open(arc, "w:gz") as tf:
        tf.add(wav, arcname="member/fx1.wav")
    track2 = dict(track, distributed_format="WAV",
                  fetch={"type": "archive-member",
                         "archive_url": "https://example.invalid/a.tar.gz",
                         "member_path": "member/fx1.wav",
                         "archive_sha256": bp.sha256_file(arc)})
    manifest2 = dict(manifest, tracks=[track2])
    bp._download = lambda url, dest: Path(dest).write_bytes(arc.read_bytes())
    try:
        bp.fetch_corpus(manifest2, td / "corpus2")
    finally:
        bp._download = orig
    check("G1/B3 archive-member fetch",
          bp.wav_pcm(td / "corpus2/fx1.wav")[1] == sha)
    # G2: data-before-fmt and truncated data rejected
    bad = td / "bad.wav"
    bad.write_bytes(b"RIFF" + struct.pack("<I", 20) + b"WAVEdata" +
                    struct.pack("<I", 4) + b"1234")
    try:
        bp.wav_pcm(bad); check("G2 data-before-fmt rejected", False)
    except ValueError:
        check("G2 data-before-fmt rejected", True)

print(json.dumps({"tests_passed": len(passed), "names": passed}, indent=1))
