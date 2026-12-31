#!/usr/bin/env python3
"""Canonical JSON + hash-chain primitives for the AI corpus-449 gate.

Implements docs/AI_CORPUS449_FREEZE.md section 9.8 canonical JSON
the section 9.9 hash test vectors / closed-schema check, and
the section 9.10 R8 checkpoint-meta validator core.
Authoring only: this tool produces no gate artifacts, authorises
no dumps or training, and touches no corpus data. Run with
--self-test to verify the section 9.9 vectors (synthetic inputs).
"""
import hashlib
import json
import sys

_INT64_MIN = -(1 << 63)
_INT64_MAX = (1 << 63) - 1
_ESCAPES = {'"': '\\"', "\\": "\\\\", "\b": "\\b", "\f": "\\f",
            "\n": "\\n", "\r": "\\r", "\t": "\\t"}


def _encode_str(s):
    out = ['"']
    for ch in s:
        if 0xD800 <= ord(ch) <= 0xDFFF:
            # Lone surrogate: not a Unicode scalar value; refuse
            # cleanly instead of a codec error at encode time.
            raise ValueError("lone surrogate in canonical string")
        if ch in _ESCAPES:
            out.append(_ESCAPES[ch])
        elif ord(ch) < 0x20:
            out.append("\\u%04x" % ord(ch))
        else:
            out.append(ch)
    out.append('"')
    return "".join(out)


def canonical_bytes(value):
    """Section 9.8 canonical JSON bytes incl. single final LF.

    Integers only (int64, no bool-as-int, no floats); object keys
    sorted lexicographically by UTF-8 bytes, recursively.
    """
    def enc(v, depth=0):
        if depth > 200:
            raise ValueError("canonical value nested too deep")
        if v is None:
            return "null"
        if v is True:
            return "true"
        if v is False:
            return "false"
        if isinstance(v, int):
            if not _INT64_MIN <= v <= _INT64_MAX:
                raise ValueError("integer outside int64 range")
            return str(v)
        if isinstance(v, str):
            return _encode_str(v)
        if isinstance(v, (list, tuple)):
            return "[" + ",".join(enc(x, depth + 1) for x in v) + "]"
        if isinstance(v, dict):
            if any(not isinstance(k, str) for k in v):
                raise ValueError("object keys must be strings")
            if any(0xD800 <= ord(c) <= 0xDFFF
                   for k in v for c in k):
                raise ValueError("lone surrogate in object key")
            items = sorted(v.items(), key=lambda kv: kv[0].encode("utf-8"))
            return "{" + ",".join(_encode_str(k) + ":"
                                  + enc(val, depth + 1)
                                  for k, val in items) + "}"
        raise ValueError("non-canonical value type: %r" % type(v).__name__)
    return (enc(value) + "\n").encode("utf-8")


def sha256_hex(data):
    return hashlib.sha256(data).hexdigest()


def check_closed(obj, required_keys, nullable_keys=()):
    """Section 9.9 closed schema: exactly the listed keys, null
    only where listed. Raises ValueError on any violation."""
    if not isinstance(obj, dict):
        raise ValueError("closed-schema value is not an object")
    if len(set(required_keys)) != len(required_keys) \
            or len(set(nullable_keys)) != len(nullable_keys) \
            or not set(nullable_keys) <= set(required_keys):
        raise ValueError("closed-schema key lists malformed")
    keys = set(obj)
    required = set(required_keys)
    if keys != required:
        raise ValueError("closed-schema keys mismatch: extra=%s missing=%s"
                         % (sorted(keys - required), sorted(required - keys)))
    for k, v in obj.items():
        if v is None and k not in nullable_keys:
            raise ValueError("null not permitted for key %r" % k)
    return obj


def chain_hash(prev_entry_bytes):
    """Access/sealed-log chain: SHA-256 of previous entry bytes."""
    return sha256_hex(prev_entry_bytes)


CHECKPOINT_META_KEYS = ["schema", "checkpoint", "kind",
                        "epoch_completed", "final", "arm", "seed",
                        "features", "loss", "rows", "invocation"]


def validate_checkpoint_meta(meta, *, gate_export):
    """Section 9.9 R8 + 9.10 validator core.

    Closed keys, schema/kind/final/arm/features/loss values and
    the exporter refusal rules. Deep ID/INV/ENV validation and
    sidecar write-once are I2/I4 authoring, not done here.
    Raises ValueError on any violation; returns meta unchanged.
    """
    check_closed(meta, CHECKPOINT_META_KEYS)  # no nullable keys
    if meta["schema"] != "ai449.checkpoint_meta/1":
        raise ValueError("bad checkpoint_meta schema")
    if meta["kind"] not in ("raw", "ema"):
        raise ValueError("kind must be raw|ema")
    epoch = meta["epoch_completed"]
    # Freeze section 9.10: .ep<ep> checkpoints record
    # epoch_completed = ep + 1 and final:true records the total
    # epoch count, so every checkpoint sidecar has
    # epoch_completed >= 1. Zero (no completed epoch) was
    # accepted, even final:true under gate export (wave334).
    if isinstance(epoch, bool) or not isinstance(epoch, int) \
            or not 1 <= epoch <= _INT64_MAX:
        raise ValueError("epoch_completed must be an int64 >= 1")
    # seed:I in the freeze schema; True/"42"/42.0/-1/2**63 all
    # passed before (wave203 numeric forgery).
    seed = meta["seed"]
    if isinstance(seed, bool) or not isinstance(seed, int) \
            or not 0 <= seed <= _INT64_MAX:
        raise ValueError("seed must be an int64 >= 0")
    # Container types for ID/[ID]/INV (deep validation remains
    # I2/I4): a string/list here is not an identity object.
    if not isinstance(meta["checkpoint"], dict) \
            or not isinstance(meta["invocation"], dict) \
            or not isinstance(meta["rows"], list) \
            or any(not isinstance(r, dict) for r in meta["rows"]):
        raise ValueError("checkpoint/invocation must be objects, "
                         "rows a list of objects")
    # rows:[ID] names the row files the arm trained/evaluated
    # on; an empty list is a checkpoint trained on nothing and
    # a duplicated entry double-claims one row file (resume
    # matching is on rows). Both were accepted, even under
    # gate export (wave334). ID shape stays I2/I4 deep
    # validation; this is container level only.
    if not meta["rows"]:
        raise ValueError("rows must be a non-empty list")
    if any(meta["rows"][i] == meta["rows"][j]
           for i in range(len(meta["rows"]))
           for j in range(i + 1, len(meta["rows"]))):
        raise ValueError("rows contains a duplicate entry")
    if not isinstance(meta["final"], bool):
        raise ValueError("final must be a bool")
    if meta["final"] and meta["kind"] != "raw":
        raise ValueError("final true only for raw checkpoint")
    if meta["arm"] not in ("control", "candidate"):
        raise ValueError("arm must be control|candidate")
    if (isinstance(meta["features"], bool)
            or not isinstance(meta["features"], int)
            or meta["features"] not in (64, 65)):
        raise ValueError("features must be 64|65")
    if meta["loss"] not in ("bce", "softmin"):
        raise ValueError("loss must be bce|softmin")
    # Only (64,bce) control and (65,softmin) candidate are legal.
    if (meta["features"], meta["loss"]) not in ((64, "bce"),
                                                (65, "softmin")):
        raise ValueError("illegal features/loss combination")
    if (meta["arm"] == "control") != (meta["features"] == 64):
        raise ValueError("arm does not match features/loss")
    # Exporter / weights-to-pt refusal (section 9.9 R8):
    if meta["kind"] != "raw":
        raise ValueError("refusing non-raw checkpoint")
    if gate_export and meta["final"] is not True:
        raise ValueError("gate export requires final raw checkpoint")
    return meta


_VECTORS = [
    ({"den": 4, "num": 1},
     "391c26a63a234cd7dbd412064f479e1924cabcc38c08f76d8d3714df0e3299cb"),
    ({"OMP_NUM_THREADS": None, "TZ": ""},
     "a363a93eaf00b08dd7f0f0c8549443c63f00774b1de43f66d44419940d6c9c76"),
    ({"bytes": 9, "fit_id": "n/a", "path": "ai449/leaves_v2.csv",
      "role": "leaves",
      "sha256": "b3cc0475bb78a5026098858e9889acf666d31062d513d303314eca31d36e72f2"},
     "e47e86d4aea752ab68d11615a3b02ec1610758e8866eb0c0e715ff74e803007f"),
]


def self_test():
    for value, expected in _VECTORS:
        got = sha256_hex(canonical_bytes(value))
        if got != expected:
            raise AssertionError("vector mismatch %r: %s != %s"
                                 % (value, got, expected))
    assert sha256_hex(b"synthetic") == \
        "b3cc0475bb78a5026098858e9889acf666d31062d513d303314eca31d36e72f2"
    assert sha256_hex(b"") == \
        "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    rows = (b"1000000,synthetic-track,heldout,0,256,1,1000000,1000000,"
            b"1000000,1000000\n2000000,synthetic-track2,heldout,1,255,1,"
            b"2000000,2000000,2000000,2000000\n")
    assert sha256_hex(rows) == \
        "4de391b2423cce3ded36e3e48fcc4833a7c5d3d29816f34e1b999878052afa5c"
    deep = cur = []
    for _ in range(300):
        nxt = []
        cur.append(nxt)
        cur = nxt
    # Closed-schema and type refusals.
    check_closed({"a": 1, "b": None}, ["a", "b"], nullable_keys=["b"])
    for bad in (lambda: check_closed({"a": 1, "x": 2}, ["a"]),
                lambda: check_closed({"a": None}, ["a"]),
                lambda: check_closed({"a": 1}, ["a", "a"]),
                lambda: canonical_bytes({"a": "\ud800"}),
                lambda: canonical_bytes({"\ud800": 1}),
                lambda: canonical_bytes(1.5),
                lambda: canonical_bytes(1 << 63),
                lambda: canonical_bytes({1: "a"}),
                lambda: canonical_bytes(deep)):
        try:
            bad()
        except ValueError:
            pass
        else:
            raise AssertionError("expected ValueError")
    # Round-trip through strict JSON for a nested value.
    sample = {"z": [1, "a/b", True, None], "a": {"den": 4, "num": -1}}
    assert json.loads(canonical_bytes(sample)) == sample
    # R8 validator refusal matrix (synthetic sidecars only).
    good = {"schema": "ai449.checkpoint_meta/1", "checkpoint": {},
            "kind": "raw", "epoch_completed": 8, "final": True,
            "arm": "candidate", "seed": 42, "features": 65,
            "loss": "softmin", "rows": [{}], "invocation": {}}
    validate_checkpoint_meta(good, gate_export=True)
    validate_checkpoint_meta(dict(good, final=False),
                             gate_export=False)
    validate_checkpoint_meta(
        dict(good, epoch_completed=1, final=False,
             rows=[{"x": 1}, {"x": 2}]), gate_export=False)
    for bad_meta, gate in (
            (dict(good, kind="ema"), False),
            (dict(good, kind="ema", final=True), False),
            (dict(good, final=False), True),
            (dict(good, schema="x"), False),
            (dict(good, epoch_completed=-1), False),
            (dict(good, epoch_completed=True), False),
            (dict(good, features=64), False),
            (dict(good, arm="control"), False),
            (dict(good, extra=1), False),
            (dict(good, features=65.0), False),
            (dict(good, seed=True), False),
            (dict(good, seed="42"), False),
            (dict(good, seed=42.0), False),
            (dict(good, seed=-1), False),
            (dict(good, seed=1 << 63), False),
            (dict(good, epoch_completed=1 << 63), False),
            (dict(good, checkpoint="x"), False),
            (dict(good, rows={}), False),
            (dict(good, rows=["x"]), False),
            (dict(good, invocation=[]), False),
            (dict(good, epoch_completed=0), True),
            (dict(good, epoch_completed=0, final=False), False),
            (dict(good, rows=[]), True),
            (dict(good, rows=[{"x": 1}, {"x": 1}]), True),
            ({k: v for k, v in good.items() if k != "seed"}, False)):
        try:
            validate_checkpoint_meta(bad_meta, gate_export=gate)
        except ValueError:
            pass
        else:
            raise AssertionError("expected ValueError: %r" % (bad_meta,))
    print("ai449_canonical self-test: OK (5 hash vectors, "
          "R8 validator matrix)")


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    else:
        sys.exit("usage: ai449_canonical.py --self-test")
