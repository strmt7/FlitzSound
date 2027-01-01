"""Metadata-only adversarial tests; no media, download or external execution."""
import copy
import hashlib
import unittest

import validate_bench_public_draft as validator


class BenchmarkMetadataGateTests(unittest.TestCase):
    @staticmethod
    def pins():
        def digest(label):
            return hashlib.sha256(label.encode('ascii')).hexdigest()
        row = {
            'encode_argv': ['invented-tool', 'encode'],
            'decode_argv': ['invented-tool', 'decode'],
            'version_argv': ['invented-tool', '--version'],
            'thread_control': 'one-thread', 'container_accounting': 'full',
            'timeout_policy': 'invented', 'track_scope': 'all87',
            'status': 'verified', 'url': 'https://example.invalid/tool.tar',
            'sha256': digest('archive'), 'licence_text_sha256': digest('notice'),
            'binary_sha256': digest('binary'), 'version_output': 'invented 1.0',
            'version': '1.0', 'argv_verified': True,
        }
        return {'pins': {name: copy.deepcopy(row) for name in ('sac-veryhigh', 'sac-best', 'alac', 'tta')}}

    def result(self, patch=None, frozen=True):
        pins = self.pins()
        if patch:
            pins['pins']['alac'].update(patch)
        errors, blockers = [], []
        validator.validate_pins(pins, frozen, errors, blockers)
        return errors, blockers

    def assert_rejected(self, patch):
        errors, _ = self.result(patch)
        self.assertTrue(errors)

    def test_valid_frozen_metadata(self):
        self.assertEqual(self.result(), ([], []))

    def test_missing_draft_pin_remains_blocker_not_error(self):
        errors, blockers = self.result({'url': None, 'sha256': None}, frozen=False)
        self.assertFalse(errors)
        self.assertEqual(len(blockers), 2)

    def test_hash_values_must_be_actual_sha256_spelling(self):
        for field in ('sha256', 'binary_sha256', 'licence_text_sha256'):
            for invalid in ('', '0'*63, 'g'*64, 'A'*64, 42):
                with self.subTest(field=field, invalid=invalid):
                    self.assert_rejected({field: invalid})

    def test_malformed_https_is_not_valid_provenance(self):
        for url in ('https://', 'https:///tool', 'https://example.invalid:99999/file',
                    'https://user:pw@example.invalid/tool', 'https://example.invalid/\nfile',
                    'https://example.invalid\\other.invalid/tool', 'https:// example.invalid/tool',
                    'https://example.invalid/tool#fragment', 'https://example.invalid/tool#',
                    'https://example.invalid:/tool', 'https://%00/tool', 'https://./tool',
                    'https://example..invalid/tool', 'https://-example.invalid/tool',
                    'https://999.999.999.999/tool', 'https://[2001:db8::1]junk/tool'):
            with self.subTest(url=url):
                self.assert_rejected({'url': url})

    def test_valid_authority_and_path_query_escapes(self):
        for url in ('https://[2001:db8::1]:443/tool', 'https://192.0.2.1/tool',
                    'https://example.invalid./tool%20name?q=%2F'):
            with self.subTest(url=url):
                self.assertEqual(self.result({'url': url}), ([], []))

    def test_http_exception_is_explicit_and_does_not_authorize_other_schemes(self):
        exception = {'decision': 'Invented test exception', 'date': '2027-01-01'}
        self.assertEqual(self.result({'url': 'http://example.invalid/tool', 'http_exception': exception}), ([], []))
        for url in ('file:///tmp/invented', 'ftp://example.invalid/tool', 'http:///file'):
            with self.subTest(url=url):
                self.assert_rejected({'url': url, 'http_exception': exception})
        self.assert_rejected({'url': 'http://example.invalid/tool', 'http_exception': {'decision': ' ', 'date': '2027-01-01'}})

    def test_verified_flag_is_boolean_true(self):
        for value in (1, 'true', [], None, False):
            with self.subTest(value=value):
                self.assert_rejected({'argv_verified': value})

    def test_frozen_commands_are_nonempty_ordered_string_vectors(self):
        for field in ('encode_argv', 'decode_argv', 'version_argv'):
            for value in (None, [], 'invented-tool', [1], [''], ['abc\0def']):
                with self.subTest(field=field, value=value):
                    self.assert_rejected({field: value})

    def test_explicit_empty_nonprogram_argument_preserved(self):
        self.assertEqual(self.result({'encode_argv': ['invented-tool', '--label', '']}), ([], []))

    def test_non_object_pin_row_fails_without_exception(self):
        pins = self.pins()
        pins['pins']['alac'] = 7
        errors, blockers = [], []
        validator.validate_pins(pins, True, errors, blockers)
        self.assertTrue(errors)

    def test_frozen_version_evidence_nonempty(self):
        for field in ('version', 'version_output'):
            for value in ('', '  ', 1, None):
                with self.subTest(field=field, value=value):
                    self.assert_rejected({field: value})

    def test_normalized_aliases_cannot_occupy_two_archival_slots(self):
        tracks = [dict(id='case-a', stratum='mono', cluster='Synthetic Name'),
                  dict(id='case-b', stratum='mono', cluster=' synthetic NAME '),
                  dict(id='case-c', stratum='mono', cluster='Other Synthetic')]
        # Compute independently from the published ordering rule, using the
        # same normalization already used for split buckets and cluster hashes.
        expected = {}
        seen = set()
        for track in sorted(tracks, key=lambda t: hashlib.sha256(
                b'flitzsound-validation87-archival-v1\x00' + t['id'].encode()).hexdigest()):
            key = track['cluster'].strip().lower()
            if key not in seen:
                seen.add(key)
                expected[track['id']] = len(seen)
        self.assertEqual(len(expected), 2)
        self.assertEqual(validator.archival_expected(tracks), expected)
        self.assertEqual(validator.archival_expected(list(reversed(tracks))), expected)


if __name__ == '__main__':
    unittest.main()
