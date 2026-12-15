#!/usr/bin/env python3
"""Compares the medians of a run's benchmarks with their recorded baselines (R-SKT-004 C2, V1).

A benchmark program writes `<name>.json` into `build/<preset>/benchmarks`: `{"benchmark": name, "median_ms": …,
"p95_ms": …}`. A baseline file holds the median each benchmark is held to, recorded on the machine that runs the
comparison: `{"benchmarks": {"<name>": {"median_ms": …}}}`. A median more than 10% over its baseline is an error that
names the benchmark and by how much it is slower; a benchmark without a baseline is listed and passes.

    python3 tools/benchmarks.py compare <results folder> --baseline <file>   exit 1 when any is too slow
"""
import argparse
import json
import sys
from pathlib import Path

LIMIT = 0.10  # how much slower than its baseline a median may be


def results(folder):
    """What each benchmark of a run measured, by name."""
    found = {}
    for path in sorted(Path(folder).glob("*.json")):
        try:
            report = json.loads(path.read_text(encoding="utf-8"))
            found[str(report["benchmark"])] = report
        except (OSError, ValueError, KeyError, TypeError):
            print(f"{path.name}: not a benchmark result", file=sys.stderr)
    return found


def compare(found, baselines):
    """One line for each benchmark, and whether all of them are within the limit."""
    lines, ok = [], True
    for name, report in found.items():
        median = float(report["median_ms"])
        p95 = report.get("p95_ms")
        measured = f"median {median:.3f} ms" + (f", p95 {float(p95):.3f} ms" if p95 is not None else "")
        base = baselines.get(name, {}).get("median_ms")
        if base is None:
            lines.append(f"{name}: {measured}; no baseline")
            continue
        change = median / float(base) - 1
        if change > LIMIT:
            ok = False
            lines.append(f"error: {name}: {measured} is {change:+.0%} over its baseline of {float(base):.3f} ms "
                         f"(at most {LIMIT:+.0%})")
        else:
            lines.append(f"{name}: {measured}, {change:+.0%} against its baseline of {float(base):.3f} ms")
    return lines, ok


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    against = commands.add_parser("compare", help="compare a run's medians with their baselines")
    against.add_argument("folder", help="the folder the benchmark programs wrote into")
    against.add_argument("--baseline", required=True, help="the baseline file")
    arguments = parser.parse_args(argv)
    found = results(arguments.folder)
    if not found:
        print(f"error: no benchmark results in {arguments.folder}", file=sys.stderr)
        return 1
    try:
        baselines = json.loads(Path(arguments.baseline).read_text(encoding="utf-8")).get("benchmarks", {})
    except (OSError, ValueError, AttributeError) as problem:
        print(f"error: the baseline {arguments.baseline} cannot be read: {problem}", file=sys.stderr)
        return 1
    lines, ok = compare(found, baselines)
    for line in lines:
        print(line, file=sys.stdout if not line.startswith("error:") else sys.stderr)
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
