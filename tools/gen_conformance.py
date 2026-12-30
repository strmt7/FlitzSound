#!/usr/bin/env python3
# SPDX-License-Identifier: AGPL-3.0-or-later
"""Regenerate the .fls conformance vectors (tests/conformance).

Written for the v0.1-preview TableVersion/leniency change (critical
TableVersion block 0x80000006, minor/may-ignore pinning, strict tag
UTF-8 and channel-mask rules; docs/FORMAT.md). Every pre-preview
vector lacks the TableVersion block and is decode-refused by preview
decoders, so the valid set must be regenerated and the invalid set
re-derived and extended. This tool is that regeneration, as one
command, so the next deliberate format change is not ad hoc again.

Modes (exactly one is required):

  --mode reencode   Landing mode. For each valid vector: insert the
                    TableVersion block into the old file, decode it
                    with tools/pydecoder.py (proving the canonical
                    PCM SHA-256 is unchanged), write that PCM as WAV,
                    re-encode with the reference encoder (--encoder)
                    at the pinned effort/frame_samples/tags below,
                    and decode the result again with pydecoder.py.
                    Any PCM-hash change aborts before anything is
                    published. Payload bytes may move beyond the
                    +44-byte header growth if encoder search changed
                    since a vector was first generated; that is
                    expected and reported per vector.
  --mode transform  Verification/fallback only, NOT the landing
                    regeneration. Inserts the TableVersion block
                    (44 bytes, at the encoder's exact position after
                    StreamInfo) and leaves every frame payload
                    byte-identical. Proves the header-only invariant
                    (PCM hashes unchanged, sizes +44) without an
                    encoder, but pins payloads produced by whatever
                    encoder search generated the old vectors.

Both modes re-derive the six historical invalid vectors from the
regenerated sine vector by the same single-field mutations as the
current set, and add seven invalid vectors for the preview rules:
table-hash mismatch, missing TableVersion block, newer minor,
duplicate TableVersion block, invalid tag UTF-8, invalid channel
mask, and a CRC-valid crafted frame whose method-1 arithmetic
payload is zero-length for a non-empty residual count.

Efforts/frame sizes are pinned per vector (never the CLI default,
so the Balanced=e5 default change cannot silently alter the set):
the original eight at effort 6 (tests/conformance/README.md,
2026-12-15), sparse vectors at e5/8192, synth/section/mode3-mlp at
e8/32768, mode3-bundle at e5/32768, bundled-c45/swap-inherit at e5
with frame_samples 65536 (their header value; the README does not
state it, it is the e5 auto size at 44.1 kHz, pinned explicit here
so an auto-policy change cannot move the vectors).

Safety: the source manifest and every source file hash are verified
before anything is written; output is built in a staging directory
and only moved into place when every vector and check has passed,
so a failed run leaves the published set untouched. --out-dir must
differ from --source-dir unless --in-place is given explicitly.
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import importlib.util
import json
import pathlib
import re
import shutil
import struct
import subprocess
import sys
import tempfile

BLOCK_STREAM_INFO = 0x80000001
BLOCK_TAGS = 0x00000002
BLOCK_SEEK = 0x00000003
BLOCK_TABLE_VERSION = 0x80000006
TABLE_BLOCK_BYTES = 44  # 8-byte block header + u32 version + 32-byte hash
SINE = "sine-stereo-16.fls"

# file -> (effort, frame_samples). See module docstring for provenance.
PINNED_ENCODE = {
    "silence-stereo-16.fls": (6, 131072),
    "sine-stereo-16.fls": (6, 131072),
    "noise-mono-24.fls": (6, 131072),
    "antiphase-16.fls": (6, 131072),
    "padded-16-in-24.fls": (6, 131072),
    "fullscale-32.fls": (6, 262144),
    "one-sample-8.fls": (6, 16384),
    "empty-stereo-16.fls": (6, 131072),
    "sparse-grid512-16.fls": (5, 8192),
    "sparse-mulaw-16.fls": (5, 8192),
    "sparse-decim-repeat2-16.fls": (5, 8192),
    "section-repeat-16.fls": (8, 32768),
    "synth-pad-16.fls": (8, 32768),
    "mode3-bundle-16.fls": (5, 32768),
    "mode3-mlp-16.fls": (8, 32768),
    "bundled-c45-16.fls": (5, 65536),
    "swap-inherit-16.fls": (5, 65536),
}

NEW_INVALID_WHY = {
    "invalid-table-version.fls":
        "TableVersion hash does not match decoder learned tables",
    "invalid-no-table-block.fls":
        "missing TableVersion block (pre-preview file)",
    "invalid-minor.fls":
        "unsupported format minor 2",
    "invalid-duplicate-table-block.fls":
        "duplicate TableVersion block",
    "invalid-tag-utf8.fls":
        "tag value is not valid UTF-8",
    "invalid-channel-mask.fls":
        "channel mask names 1 position for 2 channels",
    "invalid-zero-arith-payload.fls":
        "CRC-valid frame, zero-length arithmetic payload for "
        "non-empty residual count",
}


class RegenError(Exception):
    pass


def sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def crc32c(data: bytes) -> int:
    crc = 0xFFFFFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            crc = (crc >> 1) ^ (0x82F63B78 if crc & 1 else 0)
    return crc ^ 0xFFFFFFFF


def load_pydecoder(tools_dir: pathlib.Path):
    spec = importlib.util.spec_from_file_location(
        "flitzsound_pydecoder", tools_dir / "pydecoder.py")
    if spec is None or spec.loader is None:
        raise RegenError(f"cannot load {tools_dir / 'pydecoder.py'}")
    module = importlib.util.module_from_spec(spec)
    # Register before exec: pydecoder uses @dataclass, which looks
    # its module up in sys.modules during class creation.
    sys.modules[spec.name] = module
    spec.loader.exec_module(module)
    return module


def read_table_identity(repo_root: pathlib.Path) -> tuple[int, bytes]:
    """Version+hash from the generated header (single source of truth).

    Refuses to run before the preview TableVersion patch has landed:
    without learned_table_id.hpp there is no identity to write.
    """
    header = (repo_root / "core" / "include" / "flitzsound"
              / "learned_table_id.hpp")
    if not header.is_file():
        raise RegenError(
            f"{header} missing: land the TableVersion patch first")
    text = header.read_text()
    version = re.search(r"kLearnedTableVersion = (\d+);", text)
    hash_bytes = re.findall(r"0x([0-9a-fA-F]{2})", text)
    if version is None or len(hash_bytes) != 32:
        raise RegenError(f"cannot parse table identity from {header}")
    return int(version.group(1)), bytes(int(b, 16) for b in hash_bytes)


def parse_blocks(data: bytes) -> tuple[int, list[tuple[int, int, int]]]:
    """Return (header_len, [(block_type, block_offset, payload_len)])."""
    if len(data) < 24 or data[:8] != b"FLSND\x00\x00\x01":
        raise RegenError("bad magic in source vector")
    header_len = struct.unpack_from("<I", data, 20)[0]
    if header_len < 24 or header_len > len(data):
        raise RegenError("header_len out of range in source vector")
    blocks = []
    pos = 24
    while pos < header_len:
        if header_len - pos < 8:
            raise RegenError("truncated metadata block header")
        block_type, block_len = struct.unpack_from("<II", data, pos)
        if block_len > header_len - pos - 8:
            raise RegenError("metadata block overruns header")
        blocks.append((block_type, pos, block_len))
        pos += 8 + block_len
    if not blocks or blocks[0][0] != BLOCK_STREAM_INFO:
        raise RegenError("StreamInfo is not the first block")
    return header_len, blocks


def table_block(version: int, table_hash: bytes) -> bytes:
    return (struct.pack("<II", BLOCK_TABLE_VERSION, 36)
            + struct.pack("<I", version) + table_hash)


def insert_table_block(data: bytes, version: int,
                       table_hash: bytes) -> bytes:
    """Insert TableVersion immediately after StreamInfo.

    That is the reference encoder's block order (StreamInfo,
    TableVersion, Tags, Picture, SeekTable), so a transformed file
    is byte-identical to a re-encode whose payload search did not
    move. Seek byte offsets are relative to the first frame record
    and frame CRCs cover payloads only, so nothing else changes.
    """
    header_len, blocks = parse_blocks(data)
    if any(t == BLOCK_TABLE_VERSION for t, _, _ in blocks):
        raise RegenError("source already has a TableVersion block; "
                         "refusing to regenerate a regenerated set")
    _, first_at, first_len = blocks[0]
    insert_at = first_at + 8 + first_len
    out = bytearray(data[:insert_at]
                    + table_block(version, table_hash) + data[insert_at:])
    struct.pack_into("<I", out, 20, header_len + TABLE_BLOCK_BYTES)
    return bytes(out)


def find_block(data: bytes, wanted: int) -> tuple[int, int]:
    _, blocks = parse_blocks(data)
    for block_type, at, length in blocks:
        if block_type == wanted:
            return at, length
    raise RegenError(f"block {wanted:#x} not found")


def derive_invalid(sine: bytes, version: int,
                   table_hash: bytes) -> dict[str, bytes]:
    """All 13 invalid vectors, derived from regenerated sine bytes."""
    header_len, _ = parse_blocks(sine)
    table_at, _ = find_block(sine, BLOCK_TABLE_VERSION)
    seek_at, _ = find_block(sine, BLOCK_SEEK)
    tags_at, tags_len = find_block(sine, BLOCK_TAGS)
    out: dict[str, bytes] = {}

    def mutated(fn) -> bytes:
        data = bytearray(sine)
        fn(data)
        return bytes(data)

    # Historical six: same single-field mutations as the current set.
    out["invalid-frame-crc.fls"] = mutated(
        lambda d: d.__setitem__(-1, d[-1] ^ 0xFF))
    out["invalid-truncated.fls"] = sine[:len(sine) // 2]
    out["invalid-magic.fls"] = mutated(
        lambda d: d.__setitem__(0, d[0] ^ 0xFF))
    out["invalid-major.fls"] = mutated(
        lambda d: struct.pack_into("<H", d, 8, 9))
    # Seek entry 0 frame_samples is the last u32 of the seek payload;
    # decrementing it breaks exact total_samples coverage.
    seek_entry_samples_at = seek_at + 8 + 4 + 16
    out["invalid-seek-coverage.fls"] = mutated(
        lambda d: struct.pack_into(
            "<I", d, seek_entry_samples_at,
            struct.unpack_from("<I", d, seek_entry_samples_at)[0] - 1))
    # First frame record payload_len (record = samples, payload_len,
    # crc): claim beyond the normative payload cap.
    out["invalid-payload-length.fls"] = mutated(
        lambda d: struct.pack_into("<I", d, header_len + 4, 0xFFFFFFFF))

    # Preview seven.
    out["invalid-table-version.fls"] = mutated(
        lambda d: d.__setitem__(table_at + 12, d[table_at + 12] ^ 0xFF))
    legacy = bytearray(sine[:table_at]
                       + sine[table_at + TABLE_BLOCK_BYTES:])
    struct.pack_into("<I", legacy, 20, header_len - TABLE_BLOCK_BYTES)
    out["invalid-no-table-block.fls"] = bytes(legacy)
    out["invalid-minor.fls"] = mutated(
        lambda d: struct.pack_into("<H", d, 10, 2))
    duplicate = bytearray(
        sine[:table_at + TABLE_BLOCK_BYTES]
        + sine[table_at:table_at + TABLE_BLOCK_BYTES]
        + sine[table_at + TABLE_BLOCK_BYTES:])
    struct.pack_into("<I", duplicate, 20,
                     header_len + TABLE_BLOCK_BYTES)
    out["invalid-duplicate-table-block.fls"] = bytes(duplicate)
    tag_payload = sine[tags_at + 8:tags_at + 8 + tags_len]
    equals = tag_payload.find(b"=")
    if equals < 0 or equals + 1 >= len(tag_payload):
        raise RegenError("sine vector tag has no value to corrupt")
    bad_tag_at = tags_at + 8 + equals + 1
    out["invalid-tag-utf8.fls"] = mutated(
        lambda d: d.__setitem__(bad_tag_at, 0xFF))
    # StreamInfo payload: u32 rate, u8 channels, u8 bits, u32 mask.
    out["invalid-channel-mask.fls"] = mutated(
        lambda d: struct.pack_into("<I", d, 24 + 8 + 6, 0x1))
    out["invalid-zero-arith-payload.fls"] = craft_zero_arith(sine)
    return out


class BitWriter:
    """MSB-first payload bit writer (docs/FORMAT.md)."""

    def __init__(self) -> None:
        self.bits: list[int] = []

    def write(self, value: int, width: int) -> None:
        for shift in range(width - 1, -1, -1):
            self.bits.append((value >> shift) & 1)

    def write_ue(self, value: int) -> None:
        code = value + 1
        zeros = code.bit_length() - 1
        self.bits.extend([0] * zeros)
        self.write(code, zeros + 1)

    def write_se(self, value: int) -> None:
        self.write_ue(value * 2 if value >= 0 else -value * 2 - 1)

    def finish(self) -> bytes:
        while len(self.bits) % 8:
            self.bits.append(0)
        out = bytearray()
        for i in range(0, len(self.bits), 8):
            byte = 0
            for bit in self.bits[i:i + 8]:
                byte = (byte << 1) | bit
            out.append(byte)
        return bytes(out)


def craft_zero_arith(sine: bytes) -> bytes:
    """CRC-valid frame reaching the zero-length arithmetic refusal.

    Header is the regenerated sine header with total/frame samples
    set to the crafted frame size, PCM hash zeroed (unknown, so the
    rejection cannot be a hash mismatch), and the seek entry made
    consistent. Payload mirrors the crafted-leaf shape in
    tests/test_codec.cpp: independent channels, wasted bits 0, LPC
    leaf order 1 coefficient 0, no NLMS, then entropy method 1 with
    ue(0) payload length for 1023 residuals. A conforming decoder
    must refuse at the length; decoders without the leniency pin
    decode zeros past the payload end.
    """
    header_len, _ = parse_blocks(sine)
    header = bytearray(sine[:header_len])
    struct.pack_into("<Q", header, 24 + 8 + 10, 1024)   # total_samples
    struct.pack_into("<I", header, 24 + 8 + 18, 1024)   # frame_samples
    header[24 + 8 + 22:24 + 8 + 54] = bytes(32)         # PCM hash unknown
    seek_at, _ = find_block(sine, BLOCK_SEEK)
    struct.pack_into("<I", header, seek_at + 8 + 4 + 16, 1024)
    w = BitWriter()
    w.write(0, 3)    # independent channels
    w.write(0, 5)    # wasted bits
    w.write(0, 1)    # leaf (not split)
    w.write(3, 3)    # LPC leaf kind
    w.write(1, 6)    # order 1
    w.write(12, 5)   # shift
    w.write_se(0)    # coefficient 0
    w.write(0, 1)    # no NLMS
    w.write(0, 16)   # one warm-up sample (order 1, eff. width 16)
    w.write(1, 2)    # entropy method 1 (arithmetic)
    w.write_ue(0)    # zero-length arithmetic payload: refuse
    payload = w.finish()
    record = struct.pack("<III", 1024, len(payload), crc32c(payload))
    return bytes(header) + record + payload


def verify_source(source: pathlib.Path) -> tuple[dict, dict[str, bytes]]:
    manifest = json.loads((source / "manifest.json").read_text())
    cases = manifest["cases"]
    valid = [c for c in cases if c["valid"]]
    if {c["file"] for c in valid} != set(PINNED_ENCODE):
        raise RegenError(
            "valid vector set does not match PINNED_ENCODE; update "
            "the pinned table deliberately before regenerating")
    on_disk = {p.name for p in source.glob("*.fls")}
    if on_disk != {c["file"] for c in cases}:
        raise RegenError("manifest cases do not match .fls files on disk")
    blobs = {}
    for case in cases:
        data = (source / case["file"]).read_bytes()
        if len(data) != case["bytes"] or sha256(data) != case["file_sha256"]:
            raise RegenError(f"source {case['file']} hash/size mismatch")
        blobs[case["file"]] = data
    return manifest, blobs


def reencode_one(case: dict, transformed: bytes, encoder: str,
                 pydecoder, work: pathlib.Path) -> bytes:
    audio = pydecoder.decode_bytes(transformed)
    if audio.pcm_sha256 != case["pcm_sha256"]:
        raise RegenError(
            f"{case['file']}: PCM hash moved under TableVersion "
            "insertion; stop, this is a format bug, not a regen")
    if audio.channel_mask != 0 or audio.picture is not None:
        raise RegenError(
            f"{case['file']}: channel mask/picture would not survive "
            "the WAV round-trip; extend the generator first")
    effort, frame_samples = PINNED_ENCODE[case["file"]]
    wav = work / (case["file"] + ".wav")
    out = work / case["file"]
    wav.write_bytes(pydecoder.wav_bytes(audio))
    argv = [encoder, "encode", "--effort", str(effort),
            "--frame-samples", str(frame_samples)]
    for name, value in audio.tags:
        argv += ["--tag", f"{name}={value}"]
    argv += [str(wav), str(out)]
    # Preview CLI refuses to overwrite without --force; the staging
    # output path is fresh, so no --force is needed or wanted.
    subprocess.run(argv, check=True)
    data = out.read_bytes()
    check = pydecoder.decode_bytes(data)
    if check.pcm_sha256 != case["pcm_sha256"]:
        raise RegenError(f"{case['file']}: re-encoded PCM hash mismatch")
    if check.frame_samples != frame_samples:
        raise RegenError(f"{case['file']}: frame_samples not pinned value")
    if list(check.tags) != list(audio.tags):
        raise RegenError(f"{case['file']}: tags did not round-trip")
    return data


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--mode", choices=("reencode", "transform"),
                        required=True)
    parser.add_argument("--source-dir", default="tests/conformance")
    parser.add_argument("--out-dir",
                        help="default: <source-dir>-regen (staging copy)")
    parser.add_argument("--in-place", action="store_true",
                        help="publish into --source-dir (landing)")
    parser.add_argument("--encoder",
                        help="reference encoder binary (reencode mode)")
    parser.add_argument("--repo-root", default=".")
    parser.add_argument("--date", default=datetime.date.today().isoformat(),
                        help="date recorded in the README entry")
    args = parser.parse_args(argv)

    repo = pathlib.Path(args.repo_root)
    source = pathlib.Path(args.source_dir)
    if args.in_place:
        out_dir = source
    elif args.out_dir:
        out_dir = pathlib.Path(args.out_dir)
    else:
        out_dir = source.with_name(source.name + "-regen")
    if out_dir.resolve() == source.resolve() and not args.in_place:
        parser.error("--out-dir equals --source-dir; use --in-place")
    if args.mode == "reencode" and not args.encoder:
        parser.error("--mode reencode requires --encoder")

    try:
        version, table_hash = read_table_identity(repo)
        manifest, blobs = verify_source(source)
        pydecoder = load_pydecoder(repo / "tools")
        valid_cases = [c for c in manifest["cases"] if c["valid"]]

        staging = pathlib.Path(tempfile.mkdtemp(
            prefix="conformance-regen-",
            dir=str(out_dir.parent if out_dir.parent.exists() else ".")))
        try:
            new_valid: dict[str, bytes] = {}
            with tempfile.TemporaryDirectory() as tmp:
                for case in valid_cases:
                    transformed = insert_table_block(
                        blobs[case["file"]], version, table_hash)
                    if args.mode == "transform":
                        data = transformed
                    else:
                        data = reencode_one(case, transformed,
                                            args.encoder, pydecoder,
                                            pathlib.Path(tmp))
                    new_valid[case["file"]] = data
                    print(f"{case['file']}: {case['bytes']} -> "
                          f"{len(data)} bytes "
                          f"({len(data) - case['bytes']:+d})")
            invalid = derive_invalid(new_valid[SINE], version, table_hash)

            cases_out = []
            for case in manifest["cases"]:
                name = case["file"]
                data = new_valid[name] if case["valid"] else invalid[name]
                entry = dict(case)
                entry["file_sha256"] = sha256(data)
                entry["bytes"] = len(data)
                cases_out.append(entry)
                (staging / name).write_bytes(data)
            for name in sorted(NEW_INVALID_WHY):
                data = invalid[name]
                cases_out.append({
                    "file": name, "valid": False,
                    "why": NEW_INVALID_WHY[name],
                    "file_sha256": sha256(data), "bytes": len(data)})
                (staging / name).write_bytes(data)
            manifest_out = dict(manifest)
            manifest_out["cases"] = cases_out
            (staging / "manifest.json").write_text(
                json.dumps(manifest_out, indent=2) + "\n")
            readme = (source / "README.md").read_text()
            mode_text = (
                "re-encoded with the reference encoder at the pinned "
                "efforts/frame sizes in tools/gen_conformance.py"
                if args.mode == "reencode" else
                "transformed by inserting the TableVersion block "
                "only (payloads unchanged; NOT a reference-encoder "
                "regeneration)")
            readme += (
                f"\nRegenerated {args.date} for the v0.1 preview "
                f"TableVersion/leniency change (learned tables "
                f"v{version}): valid vectors {mode_text}; canonical "
                f"PCM SHA-256 values unchanged. Invalid set extended "
                f"with table-version, missing-block, minor, duplicate "
                f"block, tag UTF-8, channel-mask and zero-length "
                f"arithmetic-payload derivations. The set is now "
                f"{len(valid_cases)} valid / "
                f"{len(cases_out) - len(valid_cases)} invalid.\n")
            (staging / "README.md").write_text(readme)

            # Publish only now that every vector is built and checked.
            out_dir.mkdir(parents=True, exist_ok=True)
            for path in staging.iterdir():
                shutil.move(str(path), str(out_dir / path.name))
        finally:
            shutil.rmtree(staging, ignore_errors=True)
    except (RegenError, OSError, ValueError, KeyError,
            subprocess.CalledProcessError) as error:
        print(f"gen_conformance: {error}", file=sys.stderr)
        return 1
    print(f"wrote {len(cases_out)} cases "
          f"({len(valid_cases)} valid / "
          f"{len(cases_out) - len(valid_cases)} invalid) to {out_dir}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
