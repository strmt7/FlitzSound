#!/usr/bin/env python3
"""Complete existing metadata/byte-only self-tests, without corpus or tools."""
import contextlib
import hashlib
import io
from pathlib import Path
import re
import unittest
import warnings

import ai449_audio_verify
import ai449_canonical
import ai449_gate_check
import ai449_manifest_check
import ai449_row_check
import d7d4_gate_check
import pool_container
import second_decoder_confirm


class SyntheticMetadataSelfTests(unittest.TestCase):
    def run_selftest(self, fn, args, expected_return, marker):
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            result = fn(*args)
        if expected_return is None:
            self.assertIsNone(result)
        else:
            self.assertIs(type(result), int)
            self.assertEqual(result, expected_return)
        self.assertRegex(output.getvalue(), marker)

    def test_ai449_canonical_complete(self):
        self.run_selftest(ai449_canonical.self_test, (), None,
                          r"ai449_canonical self-test: OK \(5 hash vectors, R8 validator matrix\)\n$")

    def test_ai449_file_identity_complete(self):
        self.run_selftest(ai449_audio_verify.self_test, (), None,
                          r"ai449_audio_verify self-test: OK \(2 accepts, [1-9][0-9]* fail-closed refusals: .+\)\n$")

    def test_ai449_gate_complete(self):
        self.run_selftest(ai449_gate_check.self_test, (), 0,
                          r"synthetic fixture only, arithmetic only, no gate artifact\)\n$")

    def test_ai449_manifest_complete(self):
        self.run_selftest(ai449_manifest_check.self_test, (), None,
                          r"ai449_manifest_check self-test: OK \(2 accepts, [1-9][0-9]* fail-closed refusals\)\n$")

    def test_ai449_row_complete(self):
        header = (Path(__file__).resolve().parents[1] /
                  "core/include/flitzsound/enhanced_tables.hpp")
        self.run_selftest(ai449_row_check.self_test, (str(header),), 0,
                          r"ai449_row_check self-test: OK \(2 accepts, 30 refusals, synthetic fixture only\)\n$")

    def test_d7d4_gate_complete(self):
        # The validator's existing self-test takes an explicit manifest
        # mapping. Exercise every frozen stage with invented names/metadata,
        # not a corpus manifest, an encoder, or a claim about real tracks.
        ids = (d7d4_gate_check.PRIMARY12 + d7d4_gate_check.EXTRA76 +
               d7d4_gate_check.STAGE2)
        self.assertEqual(len(ids), len(set(ids)))
        manifest = {
            n: (f"{n}_invented.flac", {
                "info": {"rate": 44100 if n % 2 else 48000, "bits": 16},
                "pcm_sha256": hashlib.sha256(f"invented-{n}".encode()).hexdigest(),
            }) for n in ids
        }
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            rc = d7d4_gate_check.self_test(manifest)
        self.assertIs(type(rc), int)
        self.assertEqual(rc, 0)
        final = re.search(r"self-test: ([1-9][0-9]*)/([1-9][0-9]*) passed\n$",
                          output.getvalue())
        self.assertIsNotNone(final)
        self.assertEqual(final.group(1), final.group(2))

    def test_pool_workflow_complete(self):
        # No fls_dir argument: existing self-test uses only labelled bytes.
        with warnings.catch_warnings(record=True) as observed:
            warnings.simplefilter("always", ResourceWarning)
            self.run_selftest(pool_container.selftest, (), None,
                              r"pool_container selftest PASS \(synthetic payloads \(container correctness only\);.+\)\n$")
        self.assertFalse(any(issubclass(w.category, ResourceWarning) for w in observed),
                         "synthetic pool self-test leaked an owned file handle")

    def test_second_decoder_metadata_complete(self):
        # Only the existing canonical-byte/STREAMINFO/empty-input self-test;
        # never invoke an encoder, decoder, subprocess, or external test route.
        self.run_selftest(second_decoder_confirm.self_test, (), 0,
                          r"self-test PASS \(canonical vector, STREAMINFO parser, empty-input refusal\)\n$")


if __name__ == "__main__":
    unittest.main()
