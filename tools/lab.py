# SPDX-License-Identifier: MIT
"""Read-only capability inventory and bounded, instrumented native trials."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import platform
import re
import shutil
import subprocess
import time


ROOT = Path(__file__).resolve().parents[1]
CPUFREQ = Path("/sys/devices/system/cpu/cpufreq")
THERMAL = Path("/sys/class/thermal")
BATTERY = Path("/sys/class/power_supply/battery")
KNOWN_GROUPS = {"/", "/top-app", "/foreground", "/background", "/moderate",
                "/restricted", "/system-background"}


def read(path):
    try:
        return Path(path).read_text(errors="replace").strip()
    except OSError:
        return None


def integer(path):
    value = read(path)
    try:
        return int(value)
    except (ValueError, TypeError):
        return None


def command(*args, env=None):
    if not shutil.which(args[0]):
        return {"status": "missing", "stdout": ""}
    try:
        run = subprocess.run(args, capture_output=True, text=True, errors="replace",
                             timeout=8, check=False, env=env)
    except (OSError, subprocess.TimeoutExpired):
        return {"status": "unavailable", "stdout": ""}
    return {"status": "ok" if run.returncode == 0 else "failed", "stdout": run.stdout}


def prop(name):
    value = command("getprop", name)["stdout"].strip()
    return value if re.fullmatch(r"[a-zA-Z0-9_. -]{1,80}", value) else None


def cpu_policies():
    return sorted(CPUFREQ.glob("policy[0-9]*"), key=lambda p: int(p.name[6:]))


def device():
    return {
        "model": prop("ro.product.model"),
        "soc": prop("ro.soc.model"),
        "android_release": prop("ro.build.version.release"),
        "android_sdk": prop("ro.build.version.sdk"),
        "firmware_build": prop("ro.build.version.incremental"),
        "kernel": os.uname().release,
        "architecture": platform.machine(),
        "configured_cpus": read("/sys/devices/system/cpu/present"),
        "online_cpus": read("/sys/devices/system/cpu/online"),
        "policies": [{"name": p.name, "related_cpus": read(p / "related_cpus"),
                      "max_khz": integer(p / "cpuinfo_max_freq")} for p in cpu_policies()],
    }


def process_placement(pid):
    status = read(f"/proc/{pid}/status") or ""
    cgroups = read(f"/proc/{pid}/cgroup") or ""
    allowed = re.search(r"^Cpus_allowed_list:\s*(\S+)", status, re.M)
    groups = {}
    for line in cgroups.splitlines():
        _, controllers, path = line.split(":", 2)
        for name in {"cpu", "cpuset"} & set(controllers.split(",")):
            groups[name] = path if path in KNOWN_GROUPS else "other"
    return {"allowed_cpus": allowed[1] if allowed else None, "cgroups": groups}


def thermal_zones():
    result = {}
    for path in sorted(THERMAL.glob("thermal_zone[0-9]*")):
        name = read(path / "type")
        value = integer(path / "temp")
        if (name and name.startswith(("cpu", "gpu", "nsp", "ddr", "battery", "skin"))
                and value is not None and -40000 <= value <= 160000):
            result[f"{path.name}:{name}"] = value
    return result


def sample(pid, start):
    available = re.search(r"^MemAvailable:\s*(\d+)", read("/proc/meminfo") or "", re.M)
    return {
        "offset_s": round(time.monotonic() - start, 6),
        "placement": process_placement(pid),
        "requested_khz": {p.name: integer(p / "scaling_cur_freq") for p in cpu_policies()},
        "thermal_millicelsius": thermal_zones(),
        "battery_tenths_c": integer(BATTERY / "temp"),
        "mem_available_kib": int(available[1]) if available else None,
    }


def vendor_opencl_env():
    if not Path("/vendor/lib64/libOpenCL.so").is_file() or not Path("/system/lib64/libc++.so").is_file():
        return None
    env = os.environ.copy()
    search = ["/vendor/lib64", "/vendor/lib64/egl", "/system/lib64"]
    if env.get("PREFIX"):
        search.append(str(Path(env["PREFIX"]) / "lib"))
    if env.get("LD_LIBRARY_PATH"):
        search.append(env["LD_LIBRARY_PATH"])
    env["LD_LIBRARY_PATH"] = ":".join(search)
    preload = ["/system/lib64/libc++.so"]
    if env.get("LD_PRELOAD"):
        preload.append(env["LD_PRELOAD"])
    env["LD_PRELOAD"] = ":".join(preload)
    return env


def graphics(vendor_opencl):
    vulkan = command("vulkaninfo", "--summary")
    opencl = command("clinfo", "-l")
    icd = prop("ro.hardware.vulkan")
    device_names = re.findall(r"^\s*deviceName\s*=\s*(.+)$", vulkan["stdout"], re.M)
    if vulkan["status"] == "ok" and not device_names:
        vulkan["status"] = "no_device"
    result = {"vulkan": {"status": vulkan["status"], "devices": device_names,
                         "driver_property": icd},
              "opencl": opencl_devices(opencl)}
    binary = ROOT / "build/vulkan-device"
    if binary.is_file() and Path("/system/lib64/libvulkan.so").is_file():
        native = command(str(binary), "/system/lib64/libvulkan.so")
        result["android_vulkan_loader"] = {
            "status": native["status"], "devices": native["stdout"].splitlines()}
    if vendor_opencl:
        env = vendor_opencl_env()
        result["vendor_opencl"] = (opencl_devices(command("clinfo", "-l", env=env))
                                   if env is not None else {"status": "unavailable", "devices": []})
        smoke_binary = ROOT / "build/opencl-smoke"
        if env is not None and smoke_binary.is_file():
            smoke = command(str(smoke_binary), env=env)
            result["vendor_opencl_smoke"] = {
                "status": smoke["status"], "output": smoke["stdout"].splitlines()}
    return result


def opencl_devices(probe):
    devices = [line.strip() for line in probe["stdout"].splitlines()
               if "Device " in line or "Platform " in line]
    status = probe["status"] if devices or probe["status"] != "ok" else "no_device"
    return {"status": status, "devices": devices}


def qnn():
    root = os.environ.get("QAIRT_SDK_ROOT") or os.environ.get("QNN_SDK_ROOT")
    sdk = Path(root).expanduser() if root else None
    candidates = {
        "qnn_net_run_on_path": shutil.which("qnn-net-run") is not None,
        "qnn_net_run_in_sdk": bool(sdk and (sdk / "bin/aarch64-android/qnn-net-run").is_file()),
        "qnn_htp_lib_in_sdk": bool(sdk and (sdk / "lib/aarch64-android/libQnnHtp.so").is_file()),
        "vendor_fastrpc_visible": Path("/vendor/lib64/libcdsprpc.so").is_file(),
    }
    return {"sdk_root_configured": bool(root), "files_detected": candidates,
            "execution_tested": False}


def parse_stat(raw):
    """Read public numeric fields while discarding the possibly private comm."""
    if raw is None:
        return None
    _, separator, suffix = raw.rpartition(")")
    fields = suffix.split()
    if not separator or len(fields) < 37:
        return None
    try:
        return {"cpu_user_ticks": int(fields[11]), "cpu_system_ticks": int(fields[12]),
                "start_ticks": int(fields[19]), "last_cpu": int(fields[36])}
    except ValueError:
        return None


def observe(args):
    start = time.monotonic()
    samples = []
    identity = None
    termination = "complete"
    for index in range(args.samples):
        reading = parse_stat(read(f"/proc/{args.pid}/stat"))
        if reading is None:
            termination = "disappeared_or_unreadable"
            break
        if identity is None:
            identity = reading["start_ticks"]
        elif reading["start_ticks"] != identity:
            termination = "pid_reused"
            break
        status = read(f"/proc/{args.pid}/status") or ""
        rss = re.search(r"^VmRSS:\s*(\d+)", status, re.M)
        current = sample(args.pid, start)
        after = parse_stat(read(f"/proc/{args.pid}/stat"))
        if after is None or after["start_ticks"] != identity:
            termination = "disappeared_or_unreadable" if after is None else "pid_reused"
            break
        current["process"] = {
            "cpu_user_ticks": reading["cpu_user_ticks"],
            "cpu_system_ticks": reading["cpu_system_ticks"],
            "last_cpu": reading["last_cpu"],
            "rss_kib": int(rss[1]) if rss else None,
        }
        samples.append(current)
        if index + 1 < args.samples:
            time.sleep(args.interval)
    return {"recorded_utc": timestamp(), "device": device(),
            "ticks_per_second": os.sysconf("SC_CLK_TCK"), "interval_s": args.interval,
            "termination": termination, "samples": samples}


def bounded(low, high):
    def parse(value):
        result = int(value)
        if not low <= result <= high:
            raise argparse.ArgumentTypeError(f"expected {low} through {high}")
        return result
    return parse


def trial(args, index):
    cmd = [str(args.binary.resolve()), args.mode, str(args.workers),
           str(args.kib), str(args.iterations)]
    # taskset constrains only the new benchmark process and its workers.
    if args.cpu_list:
        cmd = ["taskset", "-c", args.cpu_list, *cmd]
    start = time.monotonic()
    samples = []
    with subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                          text=True) as proc:
        deadline = start + 12
        while proc.poll() is None and time.monotonic() < deadline:
            observed = sample(proc.pid, start)
            if observed["placement"]["allowed_cpus"] is not None:
                samples.append(observed)
            try:
                proc.wait(timeout=0.10)
            except subprocess.TimeoutExpired:
                pass
        try:
            stdout, stderr = proc.communicate(timeout=max(deadline - time.monotonic(), 0.01))
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.communicate()
            raise RuntimeError(f"trial {index} exceeded the 12-second timeout") from None
    if proc.returncode:
        raise RuntimeError(f"trial {index} failed ({proc.returncode}): {stderr.strip()}")
    return {"index": index, "outer_wall_s": round(time.monotonic() - start, 6),
            "samples": samples, **json.loads(stdout)}


def benchmark(args):
    if args.cpu_list and not re.fullmatch(r"\d+(?:-\d+)?(?:,\d+(?:-\d+)?)*", args.cpu_list):
        raise ValueError("cpu-list needs numeric IDs or ranges")
    record = {"schema_version": 1, "recorded_utc": timestamp(),
              "evidence": "verified_measurement", "device": device(),
              "context": {"scope": args.scope, "ambient_c": args.ambient_c,
                          "charger": args.charger, "compiler": args.compiler,
                          "flags": args.flags, "preflight": sample(os.getpid(), time.monotonic())},
              "test": {"mode": args.mode, "workers": args.workers, "kib_per_worker": args.kib,
                       "iterations_per_worker": args.iterations, "requested_cpu_list": args.cpu_list,
                       "pause_s": args.pause, "repeats": args.repeats}, "trials": []}
    for i in range(args.repeats):
        record["trials"].append(trial(args, i + 1))
        if i + 1 < args.repeats:
            time.sleep(args.pause)
    return record


def timestamp():
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, help="new JSON file, or stdout when omitted")
    sub = parser.add_subparsers(dest="action", required=True)
    detect = sub.add_parser("detect", help="inventory device, visible sensors and SDK files")
    detect.add_argument("--graphics", action="store_true", help="run Vulkan and OpenCL enumerators")
    detect.add_argument("--vendor-opencl", action="store_true", help="also try Android vendor library paths")
    watch = sub.add_parser("observe", help="sample an existing process without controlling it")
    watch.add_argument("pid", type=bounded(1, 4_194_304))
    watch.add_argument("--samples", type=bounded(1, 30), default=5)
    watch.add_argument("--interval", type=bounded(1, 3), default=1)
    bench = sub.add_parser("bench", help="run repeated native trials with child telemetry")
    bench.add_argument("mode", choices=("copy", "chase", "compute"))
    bench.add_argument("--binary", type=Path, default=ROOT / "build/microbench")
    bench.add_argument("--workers", type=bounded(1, 8), default=1)
    bench.add_argument("--kib", type=bounded(1, 65536), default=8192)
    bench.add_argument("--iterations", type=bounded(1, 1_000_000_000), default=64)
    bench.add_argument("--cpu-list")
    bench.add_argument("--repeats", type=bounded(1, 20), default=3)
    bench.add_argument("--pause", type=bounded(0, 60), default=1)
    bench.add_argument("--scope", default="scout")
    bench.add_argument("--ambient-c", type=float)
    bench.add_argument("--charger", choices=("connected", "disconnected", "unknown"),
                       default="unknown")
    bench.add_argument("--compiler", help="compiler used for the recorded binary")
    bench.add_argument("--flags", help="flags used for the recorded binary")
    args = parser.parse_args()
    try:
        if args.output and args.output.exists():
            raise FileExistsError(f"output already exists: {args.output}")
        if args.action == "detect":
            result = {"recorded_utc": timestamp(), "device": device(),
                      "host": sample(os.getpid(), time.monotonic()), "qnn": qnn()}
            if args.graphics or args.vendor_opencl:
                result["graphics"] = graphics(args.vendor_opencl)
        elif args.action == "observe":
            result = observe(args)
        else:
            result = benchmark(args)
        rendered = json.dumps(result, indent=2, allow_nan=False) + "\n"
        if args.output:
            with args.output.open("x") as handle:
                handle.write(rendered)
        else:
            print(rendered, end="")
    except (OSError, RuntimeError, ValueError) as exc:
        parser.exit(1, f"{exc}\n")


if __name__ == "__main__":
    main()
