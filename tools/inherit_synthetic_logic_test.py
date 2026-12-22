#!/usr/bin/env python3
"""SYNTHETIC logic test only -- NOT compression evidence.

Mirrors the pure logic of inherit_extended_probe.cpp (ue age
coding, ring cap/age, dedupe keeping smallest age, header
arithmetic, union/incremental, age histograms) on hand-made
numbers, and exercises inherit_extended_analyze.py on a synthetic JSONL.
No dumps are read; no codec quantity is measured.
"""
import json
import subprocess
import sys
import tempfile
from collections import deque
from pathlib import Path


def ue_bits(v):  # codec.cpp: 2*(bit_width(v+1)-1)+1
    return 2 * ((v + 1).bit_length() - 1) + 1


def header(hdr, cb, age):
    bits = hdr - cb - 3
    if age >= 2:
        bits += ue_bits(age - 2)
    return bits


def main():
    # Age coding table from EXTENSION_SPEC section 1.
    expect = {2: 1, 3: 3, 4: 3, 5: 5, 8: 5, 9: 7, 16: 7, 17: 9, 32: 9}
    for age, bits in expect.items():
        assert ue_bits(age - 2) == bits, (age, bits)
    # Header: hdr = 14 + cb + nlms; inherit = 11 + nlms.
    hdr, cb, nlms = 14 + 300 + 20, 300, 20
    assert header(hdr, cb, 1) == 11 + nlms
    assert header(hdr, cb, 2) == 12 + nlms
    assert header(hdr, cb, 32) == 20 + nlms

    # Ring cap 32, age = distance from newest.
    ring = deque(maxlen=32)
    for i in range(40):
        ring.append(i)
    assert len(ring) == 32 and ring[0] == 8 and ring[-1] == 39
    ages = {entry: len(ring) - idx for idx, entry in enumerate(ring)}
    assert ages[39] == 1 and ages[38] == 2 and ages[8] == 32

    # Dedupe identical (order, shift, coeffs) keeps smallest age.
    entries = [(5, (1, 2)), (3, (1, 2)), (2, (9,))]  # (age, coeffs)
    seen = {}
    for age, coeffs in entries:
        if coeffs not in seen or age < seen[coeffs]:
            seen[coeffs] = age
    assert seen[(1, 2)] == 3

    # Union / incremental / histograms on synthetic rows.
    rows = [
        # base, inherit_f, codebook_f, age_f
        (1000, 900, 850, 2),    # admitted, incr 50
        (1000, None, 990, 5),   # admitted vs base, incr 10
        (1000, 800, 820, 3),    # not admitted, incr 0
        (1000, None, None, None),
    ]
    denom = form0 = uni = admitted = 0
    age_hist = [0] * 31
    for base, inh, cod, age in rows:
        f0 = base if inh is None else min(base, inh)
        u = f0 if cod is None else min(f0, cod)
        denom += base; form0 += f0; uni += u
        if cod is not None and cod < f0:
            admitted += 1; age_hist[age - 2] += 1
    assert (denom, form0, uni) == (4000, 3700, 3640)
    assert form0 - uni == 60 and admitted == 2
    assert age_hist[0] == 1 and age_hist[3] == 1
    assert abs(100.0 * 60 / 4000 - 1.5) < 1e-12

    # inherit_extended_analyze.py on synthetic JSONL (logic only).
    def row(track, base, inh, cod, age):
        f0 = base if inh is None else min(base, inh)
        u = f0 if cod is None else min(f0, cod)
        return {"track": track, "frame": 0, "stream": 0,
                "seg_off": 0, "seg_len": 16384,
                "frame_samples": 65536, "header_frame_samples": 65536,
                "order": 12, "shift": 12, "n_primary": 16372,
                "base_bits": base, "inherit_frame_bits": inh,
                "codebook_frame_bits": cod, "codebook_frame_age": age,
                "inherit_track_bits": inh, "codebook_track_bits": cod,
                "codebook_track_age": age, "union_frame_bits": u,
                "union_track_bits": u, "incr_frame_bits": f0 - u,
                "incr_track_bits": f0 - u}
    synth = [row("a", 1000, 900, 850, 2), row("b", 1000, None, None, None)]
    here = Path(__file__).parent
    with tempfile.NamedTemporaryFile(
            "w", suffix=".jsonl", delete=False) as fh:
        for r in synth:
            fh.write(json.dumps(r) + "\n")
        path = fh.name
    out = subprocess.run(
        [sys.executable, str(here / "inherit_extended_analyze.py"), path],
        capture_output=True, text=True)
    assert out.returncode == 0, out.stderr
    got = json.loads(out.stdout)
    assert got["frame"]["incremental_bits"] == 50
    assert got["frame"]["denom_bits"] == 2000
    assert got["tracks_with_incr_gt0"] == 1
    print("synthetic logic test: PASS "
          "(age coding, ring, dedupe, union, analyze script; "
          "no compression evidence)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
