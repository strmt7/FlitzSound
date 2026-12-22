#!/usr/bin/env python3
"""Canonical JSON + hash-chain primitives for the AI corpus-449 gate.

Implements docs/AI_CORPUS449_FREEZE.md section 9.8 canonical JSON
and the section 9.9 hash test vectors / closed-schema check.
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
    def enc(v):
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
            return "[" + ",".join(enc(x) for x in v) + "]"
        if isinstance(v, dict):
            items = sorted(v.items(), key=lambda kv: kv[0].encode("utf-8"))
            return "{" + ",".join(_encode_str(k) + ":" + enc(val)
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
    # Closed-schema and type refusals.
    check_closed({"a": 1, "b": None}, ["a", "b"], nullable_keys=["b"])
    for bad in (lambda: check_closed({"a": 1, "x": 2}, ["a"]),
                lambda: check_closed({"a": None}, ["a"]),
                lambda: canonical_bytes(1.5),
                lambda: canonical_bytes(1 << 63)):
        try:
            bad()
        except ValueError:
            pass
        else:
            raise AssertionError("expected ValueError")
    # Round-trip through strict JSON for a nested value.
    sample = {"z": [1, "a/b", True, None], "a": {"den": 4, "num": -1}}
    assert json.loads(canonical_bytes(sample)) == sample
    print("ai449_canonical self-test: OK (%d vectors)" % len(_VECTORS))


if __name__ == "__main__":
    if sys.argv[1:] == ["--self-test"]:
        self_test()
    else:
        sys.exit("usage: ai449_canonical.py --self-test")
