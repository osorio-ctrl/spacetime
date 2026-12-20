#!/usr/bin/env python3
"""Measure an already running foreground SPACETIME session without injecting gestures."""
import argparse
import json
from pathlib import Path
import shlex
import statistics
import subprocess
import time

PACKAGE = "org.spacetime"


def adb(*command):
    return subprocess.check_output(["adb", *command], timeout=60)


def shell(*command):
    return adb("shell", shlex.join(command)).decode("utf8", errors="replace")


def times(layer):
    # SurfaceFlinger reports desired, actual and ready times (nanoseconds).
    result = set()
    for line in shell("dumpsys", "SurfaceFlinger", "--latency", layer).splitlines():
        columns = line.split()
        if len(columns) == 3 and columns[1].isdigit():
            stamp = int(columns[1])
            if 0 < stamp < 2**63 - 1:
                result.add(stamp)
    return result


def measurements(samples):
    if len(samples) < 2:
        return {"status": "insufficient presentation timestamps", "count": len(samples)}
    stamps = sorted(samples)
    intervals = [(b - a) / 1e6 for a, b in zip(stamps, stamps[1:])]
    ordered = sorted(intervals)
    return {
        "count": len(stamps),
        "fps": 1000 / statistics.mean(intervals),
        "interval_ms": {f"p{q}": ordered[round(q / 100 * (len(ordered) - 1))] for q in [50, 95, 99]},
        "duration_s": (stamps[-1] - stamps[0]) / 1e9,
        "present_ns": stamps,
    }


def in_foreground():
    return any("mCurrentFocus=" in row and PACKAGE in row
               for row in shell("dumpsys", "window").splitlines())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--seconds", type=float, default=10.0)
    args = parser.parse_args()
    output = args.output
    output.mkdir(parents=True, exist_ok=True)
    if not in_foreground():
        raise SystemExit("Bring SPACETIME to the foreground before measuring")
    layers = [line for line in shell("dumpsys", "SurfaceFlinger", "--list").splitlines()
              if PACKAGE in line and "SurfaceView" in line]
    metadata = {prop: shell("getprop", prop).strip() for prop in
                ["ro.product.model", "ro.product.cpu.abi", "ro.build.version.sdk", "ro.kernel.qemu"]}
    metadata["display"] = shell("wm", "size").strip()
    metadata["requested_s"] = args.seconds
    for name in ("before", "after"):
        (output / f"thermal-{name}.txt").write_text(shell("dumpsys", "thermalservice"))
        if name == "before":
            history = {layer: times(layer) for layer in layers}
            samples = {layer: set() for layer in layers}
            end = time.monotonic() + args.seconds
            while time.monotonic() < end:
                time.sleep(min(.5, max(0, end - time.monotonic())))
                for layer in layers:
                    samples[layer].update(times(layer) - history[layer])
    metadata["layers"] = {layer: measurements(rows) for layer, rows in samples.items()}
    metadata["memory"] = shell("dumpsys", "meminfo", PACKAGE)
    (output / "probe.json").write_text(json.dumps(metadata, indent=2))
    if in_foreground():
        image = adb("exec-out", "screencap", "-p")
        if image.startswith(b"\x89PNG"):
            (output / "screen.png").write_bytes(image)
    print(output / "probe.json")
    if not layers:
        print("No SurfaceView layer timestamps available")
    for layer, result in metadata["layers"].items():
        print(layer, {key: val for key, val in result.items() if key != "present_ns"})


if __name__ == "__main__":
    main()
