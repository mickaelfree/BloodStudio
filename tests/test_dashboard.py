# SPDX-License-Identifier: GPL-3.0-only
from argparse import Namespace
import json
from pathlib import Path
import re
import tempfile
import unittest

from tools.dashboard import generate, RESULTS
from tools.check_cycle import summary, METRICS


class DashboardTests(unittest.TestCase):
    def test_public_report_is_self_contained_and_has_paired_workloads(self):
        with tempfile.TemporaryDirectory() as folder:
            dest = Path(folder) / 'dashboard.html'
            generate(Namespace(output=dest, cpu='</script><script>unexpected()', ram=16, available=8,
                               rustudio='test', parallel=RESULTS / 'parallel-linux.json',
                               play=None, cycles=None, gui=None, team=None))
            html = dest.read_text()
        self.assertNotIn('<script>unexpected()', html)
        self.assertNotIn('<script src=', html)
        payload = re.search('<script type="application/json" id="data">(.*?)</script>', html)
        data = json.loads(payload[1])
        self.assertEqual(len(data['kernels']['grass_pack']['blood']), 60)
        self.assertEqual(len(data['kernels']['fixed_sim']['rust']), 60)
        rows = data['load']['rows']
        self.assertEqual({r['case'] for r in rows}, {'xml_300', 'xml_3000'})
        self.assertEqual(len(rows), 20)
        for row in rows:
            self.assertEqual(row['successes'], 32)
            self.assertGreaterEqual(row['p95_ms'], row['p50_ms'])
            self.assertEqual(len(row['successful_ms']), row['successes'])

    def test_replays_do_not_count_the_ai_delay_twice(self):
        rows = [dict({k: n for k in METRICS}, tool=tool, ai_ms=1000)
                for n in [2, 4, 8, 40] for tool in ['bloodstudio', 'rustudio']]
        report = summary(rows)
        self.assertEqual(report['bloodstudio']['total_ms'], {'p50': 6, 'p95': 40})


if __name__ == '__main__':
    unittest.main()
