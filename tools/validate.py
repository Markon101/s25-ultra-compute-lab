# SPDX-License-Identifier: MIT
"""Check numeric trial invariants, the generated table, and relative Markdown links."""
from datetime import datetime
import json
from pathlib import Path
import re
import subprocess
import sys
from urllib.parse import unquote

from compare import contract, trial_values

ROOT = Path(__file__).resolve().parents[1]
MARKDOWN_LINK = re.compile(r"!?\[[^\]\n]*\]\(([^\s)]+)\)")


def check_trial_record(path):
    record = json.loads(path.read_text())
    if record["schema_version"] != 1:
        raise ValueError("unsupported result schema")
    if record["evidence"] not in {"verified_measurement", "historical_observation"}:
        raise ValueError("invalid evidence class")
    if datetime.fromisoformat(record["recorded_utc"]).utcoffset() is None:
        raise ValueError("recorded time needs a timezone")
    test = record["test"]
    mode = test["mode"]
    workers = test["workers"]
    trials = record["trials"]
    if mode not in {"copy", "chase", "compute"} or not 1 <= workers <= 8:
        raise ValueError("invalid mode or number of workers")
    if len(trials) != test["repeats"] or not 1 <= len(trials) <= 20:
        raise ValueError("invalid number of trials")
    work = workers * test["iterations_per_worker"]
    if mode == "copy":
        work *= 1024 * test["kib_per_worker"]
    if mode == "chase" and workers != 1:
        raise ValueError("chase needs one worker")
    for i, trial in enumerate(trials, 1):
        if trial["index"] != i or trial["work_units"] != work or work <= 0:
            raise ValueError(f"trial {i} index or work count is invalid")
        if not (0 < trial["elapsed_ns"] / 1e9 <= trial["outer_wall_s"] + 1e-6):
            raise ValueError(f"trial {i} timers inconsistent")
        if len(trial["threads"]) != workers:
            raise ValueError(f"trial {i} worker count inconsistent")
        offsets = [sample["offset_s"] for sample in trial["samples"]]
        if offsets != sorted(offsets) or any(t < 0 or t > trial["outer_wall_s"] for t in offsets):
            raise ValueError(f"trial {i} sample times inconsistent")
        for thread in trial["threads"]:
            if not re.fullmatch(r"[a-f0-9]{16}", thread["checksum_hex"]):
                raise ValueError(f"trial {i} invalid checksum")


def main():
    paths = sorted((ROOT / "results").glob("*.json"))
    records = []
    source_rows = json.loads((ROOT / "docs/sources-v0.2.json").read_text())["sources"]
    source_ids = {row["id"] for row in source_rows}
    if len(source_ids) != len(source_rows):
        sys.exit("duplicate citation source IDs")
    for path in paths:
        try:
            data = json.loads(path.read_text())
            if data.get("schema_version") == 1:
                check_trial_record(path)
                records.append(path)
            elif data.get("schema_version") == 2:
                contract(data)
                trial_values(data, require_valid=False)
            elif data.get("record_kind") == "untimed correctness inventory":
                if not data["checks"] or any(not row["outcome"] for row in data["checks"]):
                    raise ValueError("missing untimed check outcomes")
            elif data.get("record_kind") == "sanitized historical evidence inventory":
                for name in ("asr", "diffusion"):
                    if data[name]["provenance_id"] not in source_ids:
                        raise ValueError(f"unknown provenance ID in {name}")
                for row in data["asr"]["cli_processing_rows"]:
                    rate = row["audio_s"] * 1000 / row["processing_ms"]
                    if round(rate) != row["printed_times_realtime"]:
                        raise ValueError("ASR historical timer ratio is inconsistent")
            elif not {"host", "device", "qnn", "recorded_utc"} <= data.keys():
                raise ValueError("invalid capability record")
        except (TypeError, KeyError, ValueError) as error:
            sys.exit(f"{path.name}: {error}")
    if not records:
        sys.exit("native benchmark records missing")
    report = str(ROOT / "tools/report.py")
    for style, name in (("markdown", "SUMMARY.md"), ("csv", "summary.csv")):
        rendered = subprocess.check_output(
            [sys.executable, report, "--format", style, *records], text=True)
        if rendered != (ROOT / "results" / name).read_text():
            sys.exit(f"results/{name} is stale, regenerate with tools/report.py")
    for path in ROOT.rglob("*.md"):
        relative = path.relative_to(ROOT)
        if relative.parts[0] in {"runs", "build", ".git"}:
            continue
        for link in MARKDOWN_LINK.findall(path.read_text()):
            if link.startswith(("https://", "http://", "mailto:", "#")):
                continue
            target = (path.parent / unquote(link.split("#", 1)[0])).resolve()
            if not target.is_relative_to(ROOT) or not target.exists():
                sys.exit(f"{relative}: unresolved relative link {link}")
    print(f"Validated {len(records)} trial records, {len(paths) - len(records)} inventories, report and relative links.")


if __name__ == "__main__":
    main()
