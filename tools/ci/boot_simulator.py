#!/usr/bin/env python3
"""Creates and starts an iPad simulator of the newest iOS runtime, and prints its id for HACKCAD_SIMULATOR, which
tools/ci/simulator.sh runs the core tests in (R-APP-908, the ios-arm64 preset)."""
import json
import subprocess
import sys


def simctl(*arguments):
    return subprocess.run(["xcrun", "simctl", *arguments], check=True, capture_output=True, text=True).stdout


def main():
    # A runtime of one device (such as iOS-27-2-iPhone19-4) can have the same version as the general one.
    runtimes = [r for r in json.loads(simctl("list", "runtimes", "--json"))["runtimes"]
                if r.get("platform") == "iOS" and r.get("isAvailable")
                and any(d.get("productFamily") == "iPad" for d in r.get("supportedDeviceTypes", []))]
    if not runtimes:
        sys.exit("no iOS simulator runtime with an iPad is installed")
    runtime = max(runtimes, key=lambda r: [int(part) for part in r["version"].split(".")])
    ipads = [d for d in runtime["supportedDeviceTypes"] if d.get("productFamily") == "iPad"]
    device = simctl("create", "HackCAD iPad", ipads[-1]["identifier"], runtime["identifier"]).strip()
    simctl("boot", device)
    simctl("bootstatus", device, "-b")
    print(device)
    return 0


if __name__ == "__main__":
    sys.exit(main())
