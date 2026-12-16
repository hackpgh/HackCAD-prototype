#!/usr/bin/env python3
"""Writes the line of a smoke build for the page of the run (R-APP-908 C5, V1): how many GoogleTest cases ran and how
they ended, with the names of those that failed or were skipped, from ctest's JUnit file, and for WebAssembly the size of the core's module.

    tools/ci/smoke_summary.py <build folder> [--module <file.wasm>]
"""
import argparse
import sys
import xml.etree.ElementTree as ElementTree
from pathlib import Path


def counts(junit):
    """(cases, failed, skipped) of a ctest JUnit file; None when there is none."""
    if not junit.is_file():
        return None
    suite = ElementTree.parse(junit).getroot()
    return int(suite.get("tests", 0)), int(suite.get("failures", 0)) + int(suite.get("errors", 0)), int(suite.get("skipped", 0))


def names(junit, kind):
    """The cases that ended so ("failure" or "skipped"), in the order of the file."""
    return [case.get("name", "?") for case in ElementTree.parse(junit).getroot().iter("testcase") if case.find(kind) is not None]


def summary(folder, module=None):
    lines = ["### %s" % folder.name]
    found = counts(folder / "junit.xml")
    if found is None:
        lines.append("- Tests: none ran")
    else:
        cases, failed, skipped = found
        lines.append("- Tests labelled `core`: %d, of which %d passed, %d failed and %d skipped"
                     % (cases, cases - failed - skipped, failed, skipped))
        for word, kind in (("Failed", "failure"), ("Skipped", "skipped")):
            lines += ["- %s: `%s`" % (word, name) for name in names(folder / "junit.xml", kind)]
    if module is not None:
        if module.is_file():
            lines.append("- `%s`: %.1f MB" % (module.name, module.stat().st_size / 1e6))
        else:
            lines.append("- `%s`: not built" % module.name)
    return "\n".join(lines) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("folder", type=Path)
    parser.add_argument("--module", type=Path)
    options = parser.parse_args()
    sys.stdout.write(summary(options.folder, options.module))
    return 0


if __name__ == "__main__":
    sys.exit(main())
