#!/usr/bin/env python3
"""Accepts pictures of the scripted tutorial steps as baselines, and lists a run's results (R-APP-907).

Each step writes into its run's output folder (`build/<preset>/acceptance`, or the `acceptance-<preset>` download of a CI
run): `<step>.new.png`, the picture of the window, and `<step>.json`, what the step found. Accepting copies the picture
to `tests/acceptance/baselines/<os>/<step>.png` with the setup it was taken with beside it in `<step>.json`; the change
is then seen in review like any other. Nothing else writes a baseline.

    python3 tools/baselines.py accept S7.01 --os linux --from <folder>   accepts one step
    python3 tools/baselines.py accept all --os linux --from <folder>     accepts every step of the folder
    python3 tools/baselines.py report <folder>                           lists the steps of a run as Markdown
"""
import argparse
import json
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASELINES = ROOT / "tests" / "acceptance" / "baselines"
SYSTEMS = ("macos", "linux", "windows")


def results(folder):
    """What each step of a run found, by step name, in the order of the names."""
    found = {}
    for path in sorted(Path(folder).glob("*.json")):
        try:
            report = json.loads(path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            continue
        if isinstance(report, dict) and report.get("step") == path.stem:
            found[path.stem] = report
    return found


def refusal(name, report, folder, system):
    """Why a step cannot be accepted, or None."""
    if report is None:
        return f"{name}: the folder has no result of this step ({name}.json)"
    if report.get("checks") != "passed":
        return f"{name}: its state checks failed, so its picture is not accepted: {report.get('failure', 'no reason given')}"
    if not (Path(folder) / f"{name}.new.png").is_file():
        return f"{name}: the folder has no picture of this step ({name}.new.png)"
    taken_on = report.get("setup", {}).get("os")
    if taken_on != system:
        return f"{name}: the picture was taken on {taken_on}, not {system}"
    return None


def accept(arguments):
    folder = Path(arguments.source)
    found = results(folder)
    names = sorted(found) if arguments.step == "all" else [arguments.step]
    if not names:
        print("the folder has no results of steps", file=sys.stderr)
        return 1
    refusals = [why for name in names if (why := refusal(name, found.get(name), folder, arguments.os))]
    if refusals:  # all or nothing: a half-accepted run is harder to review than none
        print("\n".join(refusals), file=sys.stderr)
        return 1
    target = Path(arguments.to) / arguments.os
    target.mkdir(parents=True, exist_ok=True)
    for name in names:
        shutil.copyfile(folder / f"{name}.new.png", target / f"{name}.png")
        setup = {"setup": found[name]["setup"]}
        (target / f"{name}.json").write_text(json.dumps(setup, indent=2, sort_keys=True) + "\n", encoding="utf-8")
        print(f"accepted {name} for {arguments.os}")
    return 0


def report(arguments):
    found = results(arguments.source)
    lines = ["### Acceptance steps", ""]
    if not found:
        lines.append("No step wrote a result.")
    else:
        lines += ["| Step | Checks | Picture | Started from | Why |", "|---|---|---|---|---|"]
        for name, result in found.items():
            why = result.get("failure") or result.get("difference") or ""
            lines.append(f"| {name} {result.get('title', '')} | {result.get('checks', '?')} | {result.get('picture', '?')} | "
                         f"{result.get('start', '?')} | {why.replace('|', '/')} |")
        waiting = [name for name, result in found.items() if result.get("picture") == "not accepted"]
        if waiting:
            lines += ["", f"Not accepted: {', '.join(waiting)}. After looking at the pictures of this run, accept them with "
                          "`python3 tools/baselines.py accept <step> --os <os> --from <downloaded folder>`."]
    print("\n".join(lines))
    return 0


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    accepting = commands.add_parser("accept", help="copy a step's picture into the baselines")
    accepting.add_argument("step", help="a step such as S7.01, or all")
    accepting.add_argument("--os", required=True, choices=SYSTEMS)
    accepting.add_argument("--from", dest="source", required=True, help="the output folder of a run")
    accepting.add_argument("--to", default=str(BASELINES), help=argparse.SUPPRESS)  # for the tests of this script
    accepting.set_defaults(run=accept)
    reporting = commands.add_parser("report", help="list the steps of a run as Markdown")
    reporting.add_argument("source", help="the output folder of a run")
    reporting.set_defaults(run=report)
    arguments = parser.parse_args()
    return arguments.run(arguments)


if __name__ == "__main__":
    sys.exit(main())
