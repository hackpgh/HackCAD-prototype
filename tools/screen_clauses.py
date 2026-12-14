#!/usr/bin/env python3
"""Copies the E clauses of the screens being built from the design into tests/shell/screens/clauses.json (R-APP-915).

The design is on the docs branch, which a build does not need. So what the mockup check has to know of it is committed here:
for each screen named in built.json its E clauses, and which of them its mockup leaves out because they exist only
in another state.

    python3 tools/screen_clauses.py          writes the file; run it after adding a screen or changing a clause
    python3 tools/screen_clauses.py --check  fails when the design says something else; exit code 77 without the design
"""
import argparse
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "tests" / "shell" / "screens"
NO_DESIGN = 77  # ctest reports the check as skipped


def docs_folder():
    """The worktree of the docs branch, as the project names it."""
    project = json.loads((ROOT / ".specitout" / "sdd.json").read_text(encoding="utf-8"))
    return ROOT / project["docs"]["worktree"]


def shared_parts(design):
    """The text of every component that mockups share, by name."""
    parts = {}
    for path in sorted((design / "mockups").rglob("*.mockitdown")):
        for name, body in re.findall(r"^struct (\w+)[^\n]*\{\n(.*?)^\}", path.read_text(encoding="utf-8"), re.M | re.S):
            parts[name] = body
    return parts


def pictured(mockup, parts):
    """The E clauses marked with .id("E7") in a mockup and in the shared components it uses."""
    numbered = "numbered: true" in mockup  # the shared window marks its parts only then
    found, used, todo = set(), set(), [mockup]
    while todo:
        text = todo.pop()
        for argument in re.findall(r"\.id\(([^)]*)\)", text):
            if "numbered" not in argument or numbered:
                found.update(re.findall(r'"(E\d+[a-z]?)"', argument))
        for name in set(re.findall(r"\b[A-Z]\w+(?=\s*[({])", text)) & set(parts) - used:
            used.add(name)
            todo.append(parts[name])
    return found


def read_screen(design, screen, parts):
    """The title, the E clauses and the clauses left out of the mockup."""
    folder = design / "screens" / screen
    text = (folder / "screen.md").read_text(encoding="utf-8")
    clauses = {label: re.sub(r"\s+", " ", clause).strip()
               for label, clause in re.findall(r"^(E\d+[a-z]?): (.*(?:\n  .*)*)", text, re.M)}
    shown = pictured((folder / "mockup.mockitdown").read_text(encoding="utf-8"), parts)
    return {"title": re.search(r"^title: (.*)", text, re.M).group(1), "clauses": clauses,
            "not_in_mockup": [label for label in clauses if label not in shown]}


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--check", action="store_true", help="compare instead of writing")
    parser.add_argument("--docs", type=Path, help="the docs worktree; by default the one the project names")
    parser.add_argument("--data", type=Path, default=DATA, help="the folder with built.json and clauses.json")
    options = parser.parse_args()

    design = (options.docs or docs_folder()) / "design"
    if not design.is_dir():
        print("The design is not here, so clauses.json cannot be compared with it.")
        return NO_DESIGN if options.check else 1
    parts = shared_parts(design)
    built = json.loads((options.data / "built.json").read_text(encoding="utf-8"))
    missing = [screen for screen in built if not (design / "screens" / screen / "screen.md").is_file()]
    if missing:
        print("The design has no screen " + ", ".join(missing))
        return 1
    wanted = {screen: read_screen(design, screen, parts) for screen in sorted(built)}

    target = options.data / "clauses.json"
    if options.check:
        present = json.loads(target.read_text(encoding="utf-8")) if target.is_file() else {}
        different = [s for s in sorted(set(wanted) | set(present)) if wanted.get(s) != present.get(s)]
        if different:
            print("The design has changed: " + ", ".join(different) + ". Run python3 tools/screen_clauses.py, then the tests.")
        return 1 if different else 0
    target.write_bytes((json.dumps(wanted, ensure_ascii=False, indent=2) + "\n").encode("utf-8"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
