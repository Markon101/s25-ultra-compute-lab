# SPDX-License-Identifier: MIT
import json
from pathlib import Path
import subprocess
import sys
import unittest

from tools.report import metric

ROOT = Path(__file__).resolve().parents[1]
BINARY = ROOT / "build/microbench"


class MicrobenchTest(unittest.TestCase):
    def test_native_modes(self):
        for mode, workers, expected in [("copy", 2, 4096), ("chase", 1, 2), ("compute", 2, 4)]:
            with self.subTest(mode=mode):
                result = json.loads(subprocess.check_output(
                    [BINARY, mode, str(workers), "1", "2"], timeout=5))
                self.assertEqual(result["work_units"], expected)
                self.assertEqual(len(result["threads"]), workers)
                self.assertGreater(result["elapsed_ns"], 0)

    def test_work_limit(self):
        result = subprocess.run([BINARY, "copy", "8", "65536", "64"],
                                capture_output=True, timeout=5)
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual(result.stdout, b"")

    def test_single_worker_chase(self):
        result = subprocess.run([BINARY, "chase", "2", "32", "1024"],
                                capture_output=True, timeout=5)
        self.assertNotEqual(result.returncode, 0)

    def test_sampled_trial_wrapper(self):
        result = subprocess.check_output(
            [sys.executable, ROOT / "tools/lab.py", "bench", "compute",
             "--repeats", "1", "--iterations", "4096"], timeout=8)
        record = json.loads(result)
        self.assertEqual(record["trials"][0]["work_units"], 4096)
        self.assertEqual(record["test"]["repeats"], 1)

    def test_units(self):
        for mode, expected in [("copy", 2), ("chase", 0.5), ("compute", 2000)]:
            with self.subTest(mode=mode):
                _, values = metric({"test": {"mode": mode},
                                    "trials": [{"elapsed_ns": 50, "work_units": 100}]})
                self.assertEqual(values, [expected])


if __name__ == "__main__":
    unittest.main()
