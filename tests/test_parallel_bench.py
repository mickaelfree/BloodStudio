# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import json
import shutil
import sys
import tempfile
import unittest

from tools import parallel_bench as bench


class ParallelTests(unittest.TestCase):
    def test_validate_only_the_shared_answer(self):
        target = {'ModuleScript': 5}
        data = {'types': [{'name': 'ModuleScript', 'instances': 2},
                          {'name': 'ModuleScript', 'instances': 3}]}
        self.assertTrue(bench.matches('bloodstudio', '--classes', json.dumps(data), target))
        self.assertTrue(bench.matches('rustudio', '--stats', '  9 Service\n   5 ModuleScript\n', target))
        self.assertFalse(bench.matches('rustudio', '--stats', '5 ModuleScripts\n', target))
        self.assertFalse(bench.matches('rustudio', '--stats', '5 ModuleScript\n5 ModuleScript', target))
        self.assertFalse(bench.matches('bloodstudio', '--classes', '{', target))
        self.assertFalse(bench.matches('bloodstudio', '--stats', '{"classes":{"Part":3}}',
                                       {'Part': 3, 'Workspace': 1}))

    def test_percentiles_throughput_and_failed_samples(self):
        # A wave overlaps two jobs. A failed job still occupies its slot.
        waves = [[(0, 1000000, 1024, True), (0, 3000000, 3072, True)],
                 [(9000000, 11000000, 2048, False)]]
        report = bench.summarize(waves)
        self.assertEqual(report['samples'], 3)
        self.assertEqual(report['successes'], 2)
        self.assertEqual(report['p50_ms'], 2)
        self.assertEqual(report['p95_ms'], 3)
        self.assertEqual(report['peak_rss_mib'], 3)
        self.assertEqual(report['wall_ms'], 5)
        self.assertEqual(report['throughput_per_s'], 400)

    def test_budget_rejects_high_parallel_rss_and_low_available_memory(self):
        self.assertTrue(bench.fits(16, 53000, 8192))
        self.assertFalse(bench.fits(16, 110000, 8192))
        self.assertFalse(bench.fits(1, 2000, 512))

    @unittest.skipUnless(sys.platform == 'linux' and shutil.which('cc'), 'Linux C toolchain needed')
    def test_native_meter_validates_each_output_and_exit(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            bench.compile_meter(root)
            mock = root / 'mock'
            for exit_code in [0, 7]:
                mock.write_text('#!/bin/sh\necho " 3 Part"\nexit ' + str(exit_code) + '\n')
                mock.chmod(0o700)
                rows = bench.wave(root, 'rustudio', mock, '--stats', mock, {'Part': 3}, 2, 2, None)
                self.assertEqual(len(rows), 4)
                for start, end, rss, ok in rows:
                    self.assertGreater(end, start)
                    self.assertGreater(rss, 0)
                    self.assertEqual(ok, exit_code == 0)
