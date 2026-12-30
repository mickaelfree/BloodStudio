# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import tempfile
import unittest
from tools import bench


class BenchmarkTests(unittest.TestCase):
    def test_interleaving_and_exclusion_of_warmups(self):
        calls = []
        def measure(lang):
            calls.append(lang)
            return len(calls)
        samples = bench.interleave(measure, 2, 1)
        self.assertEqual(calls, ['rust', 'blood', 'blood', 'rust', 'rust', 'blood'])
        self.assertEqual(samples, {'rust': [4, 5], 'blood': [3, 6]})

    def test_ratio_greater_than_one_means_blood_uses_less_time(self):
        out = bench.summary({'rust': [20, 40, 60], 'blood': [10, 20, 30]})
        self.assertEqual(out['paired_rust_over_blood'], 2)
        self.assertEqual(out['median_change_pct'], -50)
        self.assertEqual(out['rust']['median_ms'], 40)
        self.assertEqual(out['blood']['p95_ms'], 30)

    def test_differing_output_is_fatal(self):
        with tempfile.TemporaryDirectory() as out:
            path = Path(out) / 'wrong'
            path.write_text('#!/bin/sh\necho 12\n')
            path.chmod(0o700)
            with self.assertRaisesRegex(ValueError, 'mismatch'):
                bench.measure_checked(path, Path(out), [], b'21\n')

    def test_does_not_time_an_unsuccessful_program(self):
        with tempfile.TemporaryDirectory() as out:
            path = Path(out) / 'fails'
            path.write_text('#!/bin/sh\necho 12\nexit 1\n')
            path.chmod(0o700)
            with self.assertRaises(Exception) as err:
                bench.measure_checked(path, Path(out), [], b'12\n')
            self.assertEqual(err.exception.returncode, 1)

    def test_refuse_unpaired_samples(self):
        with self.assertRaises(ValueError):
            bench.summary({'rust': [1, 2], 'blood': [2]})
        with self.assertRaises(ValueError):
            bench.summary({'rust': [1], 'blood': [0]})
