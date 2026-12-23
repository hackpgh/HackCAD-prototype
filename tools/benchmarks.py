#!/usr/bin/env python3
"""Compares the benchmarks of two versions of HackCAD, built on the same computer (R-APP-909, R-SKT-004 C2).

A benchmark program writes `<case>.json` into `<build>/benchmarks`: `{"benchmark": case, "median_ms": …, "p95_ms": …,
"budget_ms": …}`; the budget is the limit of the definition, multiplied by how much slower this computer is than the
one it was measured on, and is left out for a case that has none. A case fails when its median is over its budget, or
more than 10% slower than the median of the old version. A case the old version does not have is new and is held to its
budget only. `run` runs the programs of both versions one after the other, and when a case fails runs them all a second
time: only what fails in both runs fails the build, since a shared computer is sometimes slow for a moment.

    python3 tools/benchmarks.py build <build folder>                  build the programs this version has
    python3 tools/benchmarks.py run <old build> <new build> [--summary FILE]   run, compare, twice if needed; exit 1
    python3 tools/benchmarks.py compare <old results> <new results>  compare two folders of results once; exit 1
"""
import argparse
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

LIMIT = 0.10  # how much slower than the old version a median may be
PROGRAMS = ("sketch_benchmark", "preview_benchmark", "rebuild_benchmark", "orbit_benchmark", "print_benchmark")
EXE = ".exe" if os.name == "nt" else ""


def results(folder):
    """What each case of a run measured, by name."""
    found = {}
    for path in sorted(Path(folder).glob("*.json")):
        try:
            report = json.loads(path.read_text(encoding="utf-8"))
            found[str(report["benchmark"])] = {"median_ms": float(report["median_ms"]),
                                               "budget_ms": report.get("budget_ms")}
        except (OSError, ValueError, KeyError, TypeError):
            print(f"{path.name}: not a benchmark result", file=sys.stderr)
    return found


def judge(old, new):
    """One row per case: both medians, the change, the budget, and what is wrong with it (`slower`, `over`)."""
    rows = []
    for name in sorted(set(old) | set(new)):
        before, now = old.get(name), new.get(name)
        row = {"name": name, "before": before and before["median_ms"], "now": now and now["median_ms"],
               "change": None, "budget": now and now["budget_ms"], "wrong": []}
        if now is None:
            row["wrong"].append("gone")
        else:
            if before is not None and before["median_ms"] > 0:
                row["change"] = now["median_ms"] / before["median_ms"] - 1
                if row["change"] > LIMIT:
                    row["wrong"].append("slower")
            if row["budget"] is not None and now["median_ms"] > float(row["budget"]):
                row["wrong"].append("over")
        rows.append(row)
    return rows


def verdict(row, second=None):
    """What the table says about a case, given its rows of the first and, if there was one, the second run."""
    if not row["wrong"]:
        return "new" if row["before"] is None else "ok"
    if row["wrong"] == ["gone"]:
        return "missing in the new version"
    if second is None:
        return ", ".join({"slower": f"slower ({row['change']:+.0%})", "over": "over its budget"}[w] for w in row["wrong"])
    both = [w for w in row["wrong"] if w in second["wrong"]]
    if not both:
        return f"ok, slower only in the first run ({row['change']:+.0%})" if "slower" in row["wrong"] \
            else "ok, over its budget only in the first run"
    return ", ".join({"slower": f"slower in both runs ({row['change']:+.0%}, {second['change']:+.0%})",
                      "over": "over its budget in both runs"}[w] for w in both)


def failed(rows):
    return [row for row in rows if row["verdict"] not in ("ok", "new") and not row["verdict"].startswith("ok,")]


def table(rows):
    """The table of the run's page (R-APP-909 C5)."""
    def ms(value, digits):
        return "—" if value is None else f"{value:.{digits}f} ms"

    lines = ["| Case | Before | Now | Change | Budget | Verdict |", "|---|---|---|---|---|---|"]
    for row in rows:
        digits = 3 if (row["now"] or row["before"] or 0) < 10 else 1
        lines.append(f"| `{row['name']}` | {'new' if row['before'] is None else ms(row['before'], digits)} | "
                     f"{ms(row['now'], digits)} | {'—' if row['change'] is None else format(round(row['change'], 2) + 0.0, '+.0%')} | "
                     f"{ms(row['budget'] and float(row['budget']), 0)} | {row['verdict']} |")
    return lines


def errors(rows):
    for row in failed(rows):
        if "slower" in row["wrong"]:
            yield (f"error: {row['name']} is {row['change']:+.0%} slower than before ({row['before']:.3f} ms, "
                   f"now {row['now']:.3f} ms; at most {LIMIT:+.0%})")
        if "over" in row["wrong"]:
            yield f"error: {row['name']}: the median of {row['now']:.3f} ms is over its budget of {float(row['budget']):.0f} ms"
        if "gone" in row["wrong"]:
            yield f"error: {row['name']}: the new version measures it no more"


def program(build, name):
    return Path(build).resolve() / "tests" / (name + EXE)


def run_program(build, name):
    """Runs one benchmark program of a build; it writes its results into `<build>/benchmarks`."""
    done = subprocess.run([str(program(build, name)), "--gtest_brief=1"], cwd=build, capture_output=True, text=True)
    print("\n".join(line for line in done.stdout.splitlines() if line and not line.startswith("Running main()")))
    return done.returncode


def one_run(old, new, programs, runner):
    """Runs each program of both versions, the old one first, and judges what they wrote."""
    for build in (old, new):
        shutil.rmtree(Path(build) / "benchmarks", ignore_errors=True)
    for name in programs:
        for build in (old, new):
            if program(build, name).exists():
                runner(Path(build), name)
    return judge(results(Path(old) / "benchmarks"), results(Path(new) / "benchmarks"))


def measure(old, new, programs, runner=run_program):
    """The rows of the table and whether the build passes: a case fails only when it fails in two runs in a row."""
    first = one_run(old, new, programs, runner)
    for row in first:
        row["verdict"] = verdict(row)
    if not failed(first):
        return first, True
    second = {row["name"]: row for row in one_run(old, new, programs, runner)}
    for row in first:
        again = second.get(row["name"], {"wrong": row["wrong"], "change": row["change"]})
        row["verdict"] = verdict(row, again)
    return first, not failed(first)


def known(listing, programs):
    """The programs that a build folder's list of targets (`cmake --build <folder> --target help`) names."""
    targets = {line.split(":")[0].strip() for line in listing.splitlines()}
    return [name for name in programs if name in targets]


def build(folder):
    names = known(subprocess.run(["cmake", "--build", folder, "--target", "help"], capture_output=True,
                                 text=True).stdout, PROGRAMS)
    print("benchmark programs of this version:", ", ".join(names) or "none")
    return subprocess.run(["cmake", "--build", folder, "--target", *names]).returncode if names else 0


def report(rows, summary=None):
    lines = table(rows)
    for line in lines:
        print(line)
    if summary:
        with open(summary, "a", encoding="utf-8") as page:
            page.write("## Benchmarks\n\nMedians in ms, the old version against this one, on the same computer. "
                       f"A case fails when it is over its budget or more than {LIMIT:.0%} slower, in two runs in a row.\n\n")
            page.write("\n".join(lines) + "\n")
    for line in errors(rows):
        print(line, file=sys.stderr)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    making = commands.add_parser("build", help="build the benchmark programs that a build folder knows")
    making.add_argument("folder")
    running = commands.add_parser("run", help="run the programs of both versions and compare them")
    running.add_argument("old", help="the build folder of the old version")
    running.add_argument("new", help="the build folder of the new version")
    running.add_argument("--summary", help="a Markdown file to add the table to (the run's page)")
    comparing = commands.add_parser("compare", help="compare two folders of results once")
    comparing.add_argument("old")
    comparing.add_argument("new")
    arguments = parser.parse_args(argv)
    if arguments.command == "build":
        return build(arguments.folder)
    if arguments.command == "run":
        rows, ok = measure(arguments.old, arguments.new, PROGRAMS)
    else:
        rows = judge(results(arguments.old), results(arguments.new))
        for row in rows:
            row["verdict"] = verdict(row)
        ok = not failed(rows)
    if not any(row["now"] is not None for row in rows):
        print(f"error: no benchmark results in {arguments.new}", file=sys.stderr)
        return 1
    report(rows, getattr(arguments, "summary", None))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
