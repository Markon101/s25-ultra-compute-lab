# SPDX-License-Identifier: MIT
from copy import deepcopy
import unittest

from tools.compare import summarize
from tools.lab import parse_stat


def record(id):
    return {
        "schema_version": 2, "id": id, "evidence": "verified_measurement",
        "platform": {"platform_id": id, "execution": "physical"},
        "backend": {"api": id, "device": id},
        "workload": {"id": "fixture", "precision": {"input": "fp32"}},
        "work": {"operations": 20, "operation_unit": "fp_ops_fma2",
                 "bytes": 32, "byte_boundary": "logical_read_write"},
        "timing": {"scope": "device_event", "clock": "event_ns", "warmup_count": 3,
                   "includes": ["kernel execution"]},
        "conditions": {"placement": None, "cooling": None, "power": None,
                       "concurrency": None, "ambient_c": None},
        "trials": [{"status": "valid", "duration_ns": 10, "note": None},
                   {"status": "failed", "duration_ns": None, "note": "Fixture failed"},
                   {"status": "valid", "duration_ns": 30, "note": None}],
    }


class ComparisonTest(unittest.TestCase):
    def test_medians_and_failures(self):
        results = summarize([record("control"), record("comparison")])
        self.assertEqual(results[1]["median_ns"], 20)
        self.assertEqual(results[1]["operations_per_s"], 1e9)
        self.assertEqual(results[1]["gb_per_s"], 1.6)
        self.assertEqual(results[1]["rejected_trials"], 1)

    def test_incompatible_experiments(self):
        for section, field, new in [
            ("workload", "precision", {"input": "fp16"}),
            ("work", "byte_boundary", "hardware_dram"),
            ("timing", "scope", "request_wall"),
            ("platform", "execution", "software"),
        ]:
            with self.subTest(field=field):
                other = deepcopy(record("candidate"))
                other[section][field] = new
                with self.assertRaisesRegex(ValueError, "mismatched"):
                    summarize([record("control"), other])

    def test_invalid_trials(self):
        other = record("candidate")
        other["trials"][0]["duration_ns"] = None
        with self.assertRaisesRegex(ValueError, "positive integer duration"):
            summarize([record("control"), other])

    def test_stat_parser(self):
        fields = ["S"] + [str(i) for i in range(1, 37)]
        self.assertEqual(parse_stat("22 (redacted ) process) " + " ".join(fields)), {
            "cpu_user_ticks": 11, "cpu_system_ticks": 12, "start_ticks": 19, "last_cpu": 36})
        self.assertIsNone(parse_stat("truncated"))


if __name__ == "__main__":
    unittest.main()
