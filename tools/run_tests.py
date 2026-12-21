"""Runs the tests side by side, as many at a time as this computer has room for.

    python3 tools/run_tests.py                          all tests of this system's preset
    python3 tools/run_tests.py -L shell                 what follows goes to ctest
    python3 tools/run_tests.py --preset win-x64 --jobs 4

A test that opens windows keeps more than one processor busy (the drawing, the rebuild), so half of the processors is the most.
What other programs use at the start is taken off, so that a build beside it keeps its share. Tests that measure a time or draw
run alone whatever the number is (cmake/HackCADAlone.cmake). `ctest --preset <preset>` runs one test after the other, as the
automatic builds do.
"""
import argparse
import os
import platform
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PRESETS = {"Darwin": "mac-arm64", "Linux": "linux-x64", "Windows": "win-x64"}


def side_by_side(processors, busy=0.0):
    """How many tests at a time, on a computer with so many processors of which others keep so many busy."""
    return max(1, min(processors // 2, int(processors - busy)))


def of_this_computer():
    if hasattr(os, "sched_getaffinity"):
        processors = len(os.sched_getaffinity(0))  # those that this program may use
    else:
        processors = os.cpu_count() or 1
    busy = os.getloadavg()[0] if hasattr(os, "getloadavg") else 0.0  # Windows does not say
    return side_by_side(processors, busy)


def main():
    parser = argparse.ArgumentParser(description="Runs the tests side by side.", epilog="What else is given goes to ctest.")
    parser.add_argument("--preset", default=PRESETS.get(platform.system()))
    parser.add_argument("--jobs", type=int, help="how many at a time; otherwise what this computer has room for")
    chosen, rest = parser.parse_known_args()
    jobs = chosen.jobs or of_this_computer()
    command = ["ctest", "--preset", chosen.preset, "--parallel", str(jobs), *rest]
    print(" ".join(command), flush=True)
    return subprocess.run(command, cwd=ROOT).returncode


if __name__ == "__main__":
    sys.exit(main())
