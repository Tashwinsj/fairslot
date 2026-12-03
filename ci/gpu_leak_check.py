#!/usr/bin/env python3
"""Fail the build when NVML GPU memory is above the recorded baseline.

--self-test checks the comparison without a GPU. A missing NVML library or an
empty baseline exits 0 with a SKIP line so machines without a GPU still pass.
"""

import argparse
import json
import sys
from pathlib import Path


def evaluate(samples, baseline, tolerance):
    leaks = []
    for gpu, used in samples.items():
        if gpu not in baseline:
            continue
        if used > baseline[gpu] + tolerance:
            leaks.append(str(gpu))
    return leaks


def self_test():
    if evaluate({"0": 100}, {"0": 100}, 10) != []:
        raise SystemExit("clean sample was reported as a leak")
    if evaluate({"0": 200}, {"0": 100}, 10) != ["0"]:
        raise SystemExit("leak sample was not detected")
    print("self-test passed")


def nvml_samples():
    try:
        import pynvml
    except ImportError:
        return None
    pynvml.nvmlInit()
    count = pynvml.nvmlDeviceGetCount()
    samples = {}
    for index in range(count):
        handle = pynvml.nvmlDeviceGetHandleByIndex(index)
        info = pynvml.nvmlDeviceGetMemoryInfo(handle)
        samples[str(index)] = int(info.used)
    return samples


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--self-test", action="store_true")
    parser.add_argument("--baseline", default=str(Path(__file__).with_name("baseline.json")))
    parser.add_argument("--tolerance-bytes", type=int)
    args = parser.parse_args()
    if args.self_test:
        self_test()
        return 0
    samples = nvml_samples()
    if samples is None:
        print("SKIP: NVML is not available")
        return 0
    data = json.loads(Path(args.baseline).read_text())
    baseline = {str(key): int(value) for key, value in data.get("gpus", {}).items()}
    tolerance = args.tolerance_bytes
    if tolerance is None:
        tolerance = int(data.get("tolerance_bytes", 64 << 20))
    if not baseline:
        print("SKIP: baseline has no GPUs")
        return 0
    leaks = evaluate(samples, baseline, tolerance)
    if leaks:
        print("GPU memory leak on " + ", ".join(leaks), file=sys.stderr)
        return 1
    print("gpu memory within baseline")
    return 0


if __name__ == "__main__":
    sys.exit(main())
