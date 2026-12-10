# SPDX-License-Identifier: MIT
from copy import deepcopy
import json
from pathlib import Path
import unittest

try:
    import jsonschema
except ModuleNotFoundError:
    jsonschema = None

from tools.compare import summarize
from tools.lab import parse_stat


def record(id):
    return {
        "schema_version": 2, "id": id, "evidence": "verified_measurement",
        "platform": {"platform_id": id, "execution": "physical", "device": "synthetic test label",
                     "architecture": "fixture", "os": "fixture", "driver": None},
        "backend": {"api": id, "device": id, "revision": "fixture",
                    "toolchain": "fixture", "flags": "fixture"},
        "workload": {"id": "fixture", "revision": "fixture", "algorithm": "fixture",
                     "shape": [2, 2], "seed": None,
                     "precision": {"input": "fp32", "weights": "fp32",
                                   "accumulator": "fp32", "output": "fp32", "storage": "fp32"},
                     "controls": {"input_sha256": "0" * 64, "reference": "fixture", "parity_gate": "exact"}},
        "work": {"operations": 20, "operation_unit": "fp_ops_fma2",
                 "bytes": 32, "byte_boundary": "logical_read_write", "accounting": "fixture"},
        "timing": {"scope": "device_event", "clock": "event_ns", "warmup_count": 3,
                   "includes": ["kernel execution"]},
        "conditions": {"placement": None, "cooling": None, "power": None,
                       "concurrency": None, "ambient_c": None},
        "provenance": {"source_ids": ["fixture"], "note": "Synthetic unit-test input"},
        "trials": [{"status": "valid", "duration_ns": 10, "note": None},
                   {"status": "failed", "duration_ns": None, "note": "Fixture failed"},
                   {"status": "valid", "duration_ns": 30, "note": None}],
    }


class ComparisonTest(unittest.TestCase):
    @unittest.skipIf(jsonschema is None, "CI supplies the optional jsonschema validator")
    def test_version_two_schema(self):
        path = Path(__file__).resolve().parents[1] / "schemas/benchmark-v2.schema.json"
        schema = json.loads(path.read_text())
        jsonschema.Draft202012Validator.check_schema(schema)
        jsonschema.validate(record("synthetic"), schema)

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
