# SPDX-License-Identifier: MIT
"""Compare equal-work trial records from different compute backends."""
import argparse
import csv
import json
from pathlib import Path
from statistics import median
import sys


def contract(record):
    if record["schema_version"] != 2:
        raise ValueError("comparison needs schema version 2")
    timing = record["timing"]
    return {
        "workload": record["workload"],
        "timed scope": timing["scope"],
        "included phases": sorted(timing["includes"]),
        "warmup count": timing["warmup_count"],
        "work including byte and operation accounting": record["work"],
        "execution class": record["platform"]["execution"],
        "evidence class": record["evidence"],
    }


def trial_values(record, require_valid=True):
    accepted = []
    for trial in record["trials"]:
        duration = trial["duration_ns"]
        if trial["status"] == "valid":
            if type(duration) is not int or duration <= 0:
                raise ValueError(f"{record['id']}: accepted trial needs a positive integer duration")
            accepted.append(duration)
        elif trial["status"] not in {"failed", "invalid"} or not trial["note"]:
            raise ValueError(f"{record['id']}: rejected trial needs a status and reason")
    if require_valid and not accepted:
        raise ValueError(f"{record['id']}: no accepted trials")
    work = record["work"]
    for key, unit in (("operations", "operation_unit"), ("bytes", "byte_boundary")):
        if (type(work[key]) is not int or work[key] < 0 or
                (work[key] == 0) != (work[unit] == "none")):
            raise ValueError(f"{record['id']}: inconsistent {key} accounting")
    return accepted


def summarize(records):
    if len(records) < 2 or len({r["id"] for r in records}) != len(records):
        raise ValueError("comparison needs at least two distinct record IDs")
    expected = contract(records[0])
    for record in records[1:]:
        current = contract(record)
        mismatches = [key for key in expected if expected[key] != current[key]]
        if mismatches:
            raise ValueError(f"{record['id']}: mismatched {', '.join(mismatches)}")
    rows = []
    for record in records:
        values = trial_values(record)
        middle = median(values)
        work = record["work"]
        conditions = record["conditions"]
        rows.append({
            "id": record["id"], "platform": record["platform"]["platform_id"],
            "backend": record["backend"]["api"], "device": record["backend"]["device"],
            "scope": record["timing"]["scope"], "clock": record["timing"]["clock"],
            "evidence": record["evidence"],
            "valid_trials": len(values), "rejected_trials": len(record["trials"]) - len(values),
            "median_ns": middle, "minimum_ns": min(values), "maximum_ns": max(values),
            "operation_unit": work["operation_unit"],
            "operations_per_s": work["operations"] * 1e9 / middle if work["operations"] else None,
            "byte_boundary": work["byte_boundary"],
            "gb_per_s": work["bytes"] / middle if work["bytes"] else None,
            "placement": conditions["placement"], "cooling": conditions["cooling"],
            "power": conditions["power"], "concurrency": conditions["concurrency"],
            "ambient_c": conditions["ambient_c"],
        })
    return rows


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--format", choices=("json", "csv"), default="json")
    parser.add_argument("records", nargs="+", type=Path)
    args = parser.parse_args()
    try:
        rows = summarize([json.loads(p.read_text()) for p in args.records])
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.exit(1, f"{exc}\n")
    if args.format == "csv":
        writer = csv.DictWriter(sys.stdout, fieldnames=list(rows[0]), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)
    else:
        print(json.dumps(rows, indent=2, allow_nan=False))


if __name__ == "__main__":
    main()
